#!/usr/bin/env python3
"""Exercise the actual NEXT DMA-heap ioctl and ION adapter callbacks."""

from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import textwrap
import unittest


ROOT = Path(__file__).resolve().parents[1]
ION = ROOT / "drivers/staging/android/ion/ion.c"
HEAP = ROOT / "drivers/dma-buf/dma-heap.c"


def extract(path, name, prefix):
    source = path.read_text()
    match = re.search(r"(?m)^" + prefix + re.escape(name) + r"\([^;]*?\)\s*\{", source, re.S)
    if match is None:
        raise AssertionError("missing implementation: " + name)
    depth = 0
    state = "code"
    escaped = False
    for pos in range(match.end() - 1, len(source)):
        char = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "code":
            if char == '"':
                state = "string"
            elif char == "'":
                state = "char"
            elif char == "/" and nxt == "*":
                state = "comment"
            elif char == "/" and nxt == "/":
                state = "line"
            elif char == "{":
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    return source[match.start():pos + 1] + "\n"
        elif state in ("string", "char"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (state == "char" and char == "'"):
                state = "code"
        elif state == "comment" and char == "*" and nxt == "/":
            state = "code"
        elif state == "line" and char == "\n":
            state = "code"
    raise AssertionError("unterminated implementation: " + name)


def initializer(path, name):
    source = path.read_text()
    pattern = r"static const struct dma_heap_ops\s+" + re.escape(name) + r"\s*=\s*\{"
    match = re.search(pattern, source)
    if match is None:
        raise AssertionError("missing heap ops: " + name)
    return source[match.start():source.index("\n};", match.end()) + 4] + "\n"


class AdapterTest(unittest.TestCase):
    def test_all_owner_and_heap_flags(self):
        if not shutil.which("cc"):
            self.skipTest("C compiler unavailable")

        actual = "\n".join((
            extract(ION, "ion_alloc_para_process", r"static int "),
            extract(ION, "ion_ohos_allocate", r"static struct dma_buf \*"),
            initializer(ION, "ion_ohos_ops"),
            extract(HEAP, "dma_heap_buffer_alloc", r"struct dma_buf \*"),
            extract(HEAP, "dma_heap_bufferfd_alloc", r"int "),
            extract(HEAP, "dma_heap_ioctl_allocate", r"static long "),
        ))
        harness = r'''
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <linux/types.h>
#include "include/uapi/linux/dma-heap.h"
#include "drivers/staging/android/uapi/ion.h"
#define DMA_HEAP_FLAG_CAMERA_CMA (1U << 4)
#define PAGE_ALIGN(x) (((x) + 4095UL) & ~4095UL)
#define BIT(n) (1U << (n))
#define SZ_1G (1UL << 30)
#define SZ_2M (2UL << 20)
#define ION_ALL_HEAP (~0U)
#define ION_SYSTEM_HEAP_ID 0
#define ION_IRIS_HEAP_ID 18
#define ION_IRIS_DAEMON_HEAP_ID 23
#define ION_CAMERA_HEAP_ID 19
#define ION_CAMERA_DAEMON_HEAP_ID 6
#define ION_DRM_HEAP_ID 20
#define ION_DRM_CPA_HEAP_ID 22
#define CONFIG_ZONE_MEDIA_OPT 1
#define _ion_debug_print_info(...) ((void)0)
#define pr_err(...) ((void)0)
#define IS_ERR(p) ((uintptr_t)(p) >= (uintptr_t)-4095)
#define PTR_ERR(p) ((int)(intptr_t)(p))
#define ERR_PTR(e) ((struct dma_buf *)(intptr_t)(e))
#define ion_debug_get_meminfo(p) ((void)0)
#define ion_debug_get_timeinfo(...) ((void)0)
#define ion_debug_print_info(...) ((void)0)
typedef uint64_t u64;

struct dma_buf { unsigned int tag; };
struct dma_heap;
struct dma_heap_ops {
    struct dma_buf *(*allocate)(struct dma_heap *, unsigned long, unsigned long, unsigned long);
    long (*get_pool_size)(struct dma_heap *);
    unsigned int valid_heap_flags;
};
struct dma_heap { const struct dma_heap_ops *ops; };
struct file { struct dma_heap *private_data; };
struct ion_debug_info { int unused; };
static int ion_alloc_para_process(struct ion_debug_info *, size_t *,
				  unsigned int *, unsigned int *);
static struct dma_buf token;
static unsigned int calls, want_mask, want_flags, want_mode, want_fd_flags, failure;
static unsigned int want_initial_mask, want_normalized_mask;

struct dma_buf *ion_alloc_dmabuf(size_t len, unsigned int mask, unsigned int flags,
                                 unsigned int mode)
{
    calls++;
    struct ion_debug_info debug;
    size_t aligned = len;
    unsigned int normalized_mask = mask;
    unsigned int normalized_flags = flags;
    assert(ion_alloc_para_process(&debug, &aligned, &normalized_mask,
                                  &normalized_flags) == 0);
    assert(len == 4096);
    assert(aligned == PAGE_ALIGN(4096));
    assert(mask == want_initial_mask);
    assert(normalized_mask == want_normalized_mask);
    assert(normalized_flags == (flags |
        ((mask & (1U << ION_CAMERA_HEAP_ID)) ?
         ION_FLAG_NO_SHRINK_BUFFER | ION_FLAG_ALLOC_NOWARN_BUFFER : 0)));
    assert(mask == want_mask);
    assert(flags == want_flags);
    assert(mode == want_mode);
    return failure & 1U ? ERR_PTR(-ENOMEM) : &token;
}
int dma_buf_fd(struct dma_buf *buf, unsigned int flags)
{
    assert(buf == &token);
    assert(flags == want_fd_flags);
    return failure & 2U ? -EMFILE : 37;
}
void dma_buf_put(struct dma_buf *buf)
{
    assert(buf == &token);
}

#define ION_FLAG_CAM_CMA_BUFFER (1U << 10)
''' + actual + r'''
int main(void)
{
    _Static_assert(sizeof(struct dma_heap_allocation_data) == 24, "DMA-heap UAPI size");
    _Static_assert(DMA_HEAP_IOCTL_ALLOC == 0xc0184800UL, "DMA-heap ioctl value");
    struct dma_heap heap = { .ops = &ion_ohos_ops };
    struct file file = { .private_data = &heap };
    assert(heap.ops->valid_heap_flags == (ION_FLAG_CACHED | DMA_HEAP_FLAG_CAMERA_CMA));

    unsigned int legal = ION_FLAG_CACHED | DMA_HEAP_FLAG_CAMERA_CMA;
    for (unsigned int owner = 0; owner < 256; owner++) {
        for (unsigned int low = 0; low < 256; low++) {
            struct dma_heap_allocation_data arg = {
                .len = 4096, .fd_flags = O_RDWR | O_CLOEXEC,
                .heap_flags = ((uint64_t)owner << 56) | low,
            };
            want_mode = O_RDWR;
            want_fd_flags = O_RDWR | O_CLOEXEC;
            want_mask = (1U << ION_SYSTEM_HEAP_ID) |
                ((low & DMA_HEAP_FLAG_CAMERA_CMA) ? (1U << ION_CAMERA_HEAP_ID) : 0);
            want_initial_mask = want_mask;
            want_normalized_mask = (low & DMA_HEAP_FLAG_CAMERA_CMA) ?
                (1U << ION_SYSTEM_HEAP_ID) : want_mask;
            want_flags = (low & ION_FLAG_CACHED) |
                ((low & DMA_HEAP_FLAG_CAMERA_CMA) ? ION_FLAG_CAM_CMA_BUFFER : 0);
            calls = 0; failure = 0;
            int rc = dma_heap_ioctl_allocate(&file, &arg);
            if (low & ~legal) {
                assert(rc == -EINVAL && !calls && !arg.fd);
            } else {
                assert(rc == 0 && calls == 1 && arg.fd == 37);
            }
        }
    }

    for (unsigned int bit = 32; bit < 56; bit++) {
        struct dma_heap_allocation_data arg = {
            .len = 4096, .fd_flags = O_RDWR | O_CLOEXEC,
            .heap_flags = ((uint64_t)0xff << 56) | ION_FLAG_CACHED | (1ULL << bit),
        };
        assert(dma_heap_ioctl_allocate(&file, &arg) == -EINVAL && !calls);
    }

    struct dma_heap_allocation_data arg = {
        .len = 4096, .fd_flags = O_RDWR | O_CLOEXEC,
        .heap_flags = ((uint64_t)0x12 << 56) | ION_FLAG_CACHED | DMA_HEAP_FLAG_CAMERA_CMA,
    };
    want_mode = O_RDWR;
    want_mask = (1U << ION_SYSTEM_HEAP_ID) | (1U << ION_CAMERA_HEAP_ID);
    want_flags = ION_FLAG_CACHED | ION_FLAG_CAM_CMA_BUFFER;
    want_initial_mask = want_mask;
    want_normalized_mask = 1U << ION_SYSTEM_HEAP_ID;
    failure = 1; calls = 0;
    assert(dma_heap_ioctl_allocate(&file, &arg) == -ENOMEM && calls == 1);
    failure = 2;
    assert(dma_heap_ioctl_allocate(&file, &arg) == -EMFILE && calls == 2);
    arg.fd = 9;
    assert(dma_heap_ioctl_allocate(&file, &arg) == -EINVAL && calls == 2);

    printf("owner_tags=256 lower_flag_combinations=256 reserved_bits=checked CMA_camera_ID=checked cleanup=checked\n");
}
'''
        with tempfile.TemporaryDirectory(prefix="next-ion-heap-") as temp:
            cfile = Path(temp) / "adapter.c"
            exe = Path(temp) / "adapter"
            cfile.write_text(textwrap.dedent(harness))
            built = subprocess.run(
                ["cc", "-std=gnu11", "-Wall", "-Werror", "-fsanitize=undefined",
                 "-fno-sanitize-recover=all", "-I", str(ROOT), str(cfile), "-o", str(exe)],
                capture_output=True, text=True, timeout=20
            )
            self.assertEqual(built.returncode, 0, built.stderr[-3000:])
            ran = subprocess.run([str(exe)], capture_output=True, text=True, timeout=10)
            self.assertEqual(ran.returncode, 0, ran.stderr[-2000:])
            self.assertIn("owner_tags=256 lower_flag_combinations=256", ran.stdout)


if __name__ == "__main__":
    unittest.main()
