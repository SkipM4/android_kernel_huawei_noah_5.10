#!/usr/bin/env python3
"""Pack a kernel into the local HARMONY! container without flashing it."""

import argparse
import gzip
import hashlib
import os
import struct
import sys
import zlib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_BASE = ROOT.parent / "images/backup/NOH-204.1.0.73/boot.img"
DEFAULT_KERNEL = ROOT / "out/ohos/arch/arm64/boot/Image.gz"

MAGIC = b"HARMONY!"
KERNEL_SIZE_OFFSET = 8
PAGE_SIZE_OFFSET = 0x24
ARM64_MAGIC_OFFSET = 56
ARM64_MAGIC = b"ARMd"


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def put_u32(data, offset, value):
    struct.pack_into("<I", data, offset, value)


def load_container(path):
    container = path.read_bytes()
    if len(container) < PAGE_SIZE_OFFSET + 4 or container[:8] != MAGIC:
        raise SystemExit("base image is not a HARMONY! container")
    kernel_size = u32(container, KERNEL_SIZE_OFFSET)
    page_size = u32(container, PAGE_SIZE_OFFSET)
    if page_size == 0 or page_size & (page_size - 1):
        raise SystemExit("base image has an invalid page size")
    if page_size + kernel_size > len(container):
        raise SystemExit("base kernel slot exceeds the container")
    return container, kernel_size, page_size


def gzip_payload(payload, label):
    try:
        decompressor = zlib.decompressobj(16 + zlib.MAX_WBITS)
        raw = decompressor.decompress(payload) + decompressor.flush()
    except zlib.error as exc:
        raise SystemExit(f"{label} is not a valid gzip stream: {exc}")
    consumed = len(payload) - len(decompressor.unused_data)
    if consumed != len(payload):
        raise SystemExit(f"{label} has trailing data after its gzip stream")
    if len(raw) < ARM64_MAGIC_OFFSET + len(ARM64_MAGIC) or \
            raw[ARM64_MAGIC_OFFSET:ARM64_MAGIC_OFFSET + len(ARM64_MAGIC)] != ARM64_MAGIC:
        raise SystemExit(f"{label} does not contain an ARM64 Image header")
    return raw


def verify(base_path, kernel_path, output_path):
    base, old_size, page_size = load_container(base_path)
    kernel = kernel_path.read_bytes()
    gzip_payload(base[page_size:page_size + old_size], "base kernel")
    gzip_payload(kernel, "candidate kernel")
    if len(kernel) > old_size:
        raise SystemExit(
            f"candidate kernel is too large ({len(kernel)} > reserved {old_size})"
        )

    if not output_path.is_file():
        raise SystemExit("packed image is absent")
    check = output_path.read_bytes()
    if len(check) != len(base):
        raise SystemExit("packed image size differs from the base container")
    if check[:8] != MAGIC or u32(check, KERNEL_SIZE_OFFSET) != len(kernel):
        raise SystemExit("packed header verification failed")
    expected_header = bytearray(base[:page_size])
    put_u32(expected_header, KERNEL_SIZE_OFFSET, len(kernel))
    if check[:page_size] != expected_header:
        raise SystemExit("packed header changed outside the kernel size field")
    if check[page_size:page_size + len(kernel)] != kernel:
        raise SystemExit("packed kernel bytes do not match the candidate")
    end = page_size + old_size
    if check[page_size + len(kernel):end] != b"\0" * (old_size - len(kernel)):
        raise SystemExit("old kernel slot was not cleared completely")
    if check[end:] != base[end:]:
        raise SystemExit("bytes outside the kernel slot changed")

    print("mode=offline-pack-verify")
    print("container_magic=HARMONY!")
    print("output=" + str(output_path))
    print("container_bytes=" + str(len(check)))
    print("page_size=" + str(page_size))
    print("kernel_bytes=" + str(len(kernel)))
    print("kernel_sha256=" + hashlib.sha256(kernel).hexdigest())
    print("container_sha256=" + hashlib.sha256(check).hexdigest())
    print("signature=not-added")
    print("flash_or_push=not-performed")


def pack(base_path, kernel_path, output_path):
    base, old_size, page_size = load_container(base_path)
    kernel = kernel_path.read_bytes()
    gzip_payload(base[page_size:page_size + old_size], "base kernel")
    gzip_payload(kernel, "candidate kernel")
    if len(kernel) > old_size:
        raise SystemExit(
            f"candidate kernel is too large ({len(kernel)} > reserved {old_size})"
        )
    output_path.parent.mkdir(parents=True, exist_ok=True)
    if output_path.exists():
        raise SystemExit(f"refusing to overwrite existing output: {output_path}")
    packed = bytearray(base)
    put_u32(packed, KERNEL_SIZE_OFFSET, len(kernel))
    start = page_size
    end = start + old_size
    packed[start:end] = b"\0" * old_size
    packed[start:start + len(kernel)] = kernel
    with output_path.open("xb") as stream:
        stream.write(packed)
    os.chmod(output_path, 0o600)
    verify(base_path, kernel_path, output_path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", type=Path, default=DEFAULT_BASE)
    parser.add_argument("--kernel", type=Path, default=DEFAULT_KERNEL)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--verify", action="store_true",
                        help="verify an existing offline-packed image")
    args = parser.parse_args()
    if not args.base.is_file() or not args.kernel.is_file():
        raise SystemExit("base image or candidate kernel is absent")
    if args.verify:
        verify(args.base, args.kernel, args.output)
    else:
        pack(args.base, args.kernel, args.output)


if __name__ == "__main__":
    sys.exit(main())
