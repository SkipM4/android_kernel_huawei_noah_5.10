#!/usr/bin/env python3
"""Compare trusted Code Sign/XPM declarations to the 4.1.0.73 ARM64 layout."""

import argparse
from pathlib import Path
import re
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]

# Stock BTF: record size, then (member, byte offset, byte width). Checking
# reserved arrays matters: the same ioctl number can hide a different layout.
VERITY_PREFIX = (
    ("version", 0, 4), ("hash_algorithm", 4, 4), ("block_size", 8, 4),
    ("salt_size", 12, 4), ("salt_ptr", 16, 8), ("sig_size", 24, 4),
    ("__reserved1", 28, 4), ("sig_ptr", 32, 8),
)
LAYOUTS = {
    "fsverity_enable_arg": (128, VERITY_PREFIX + (("__reserved2", 40, 88),)),
    "code_sign_enable_arg": (128, VERITY_PREFIX + (
        ("__reserved2", 40, 56), ("tree_offset", 96, 8), ("root_hash_ptr", 104, 8),
        ("data_size", 112, 8), ("flags", 120, 4), ("cs_version", 124, 4),
    )),
    "code_sign_descriptor": (256, (
        ("version", 0, 1), ("hash_algorithm", 1, 1), ("log_blocksize", 2, 1),
        ("salt_size", 3, 1), ("sig_size", 4, 4), ("data_size", 8, 8),
        ("root_hash", 16, 64), ("salt", 80, 32), ("flags", 112, 4),
        ("__reserved1", 116, 4), ("tree_offset", 120, 8), ("__reserved2", 128, 127),
        ("cs_version", 255, 1), ("signature", 256, 0),
    )),
    "cert_chain_info": (64, (
        ("signing_length", 0, 4), ("issuer_length", 4, 4), ("signing_ptr", 8, 8),
        ("issuer_ptr", 16, 8), ("path_len", 24, 4), ("cert_type", 28, 4),
        ("__reserved", 32, 32),
    )),
    "xpm_config": (88, (
        ("region_addr", 0, 8), ("region_length", 8, 8), ("id_type", 16, 4),
        ("ownerid", 20, 64),
    )),
    "xpm_region": (16, (("addr_start", 0, 8), ("addr_end", 8, 8))),
    "cs_info": (8, (("id_type", 0, 4), ("ownerid", 4, 4))),
}

# Request words observed in the stock ARM64 system components, not inferred
# from the candidate's _IOW macros.
REQUESTS = {
    "fsverity_enable_arg": {"FS_IOC_ENABLE_VERITY": 0x40806685},
    "code_sign_enable_arg": {"FS_IOC_ENABLE_CODE_SIGN": 0x408066C8},
    "cert_chain_info": {"ADD_CERT_CHAIN": 0x40406B01, "REMOVE_CERT_CHAIN": 0x40406B02},
    "xpm_config": {"XPM_SET_REGION": 0x40587801, "XPM_SET_OWNERID": 0x40587802},
}

PREAMBLE = """
#include <asm-generic/ioctl.h>
typedef unsigned char __u8;
typedef int __s32;
typedef unsigned int __u32, __le32, uint32_t;
typedef unsigned long long __u64, __le64;
typedef unsigned long uint64_t;
"""


def sources(kernel, modules):
    signing = modules / "code_sign" if modules else kernel / "fs/code_sign"
    xpm = (modules / "xpm" if modules else kernel / "security/xpm") / "core"
    verity = kernel / "include/uapi/linux/fsverity.h"
    types = kernel / "include/linux/xpm_types.h"
    return {
        "fsverity_enable_arg": (verity,),
        "code_sign_enable_arg": (verity,),
        "code_sign_descriptor": (kernel / "include/linux/code_sign.h",),
        "cert_chain_info": (signing / "code_sign_ioctl.h",),
        "xpm_config": (xpm / "xpm_misc_device.h", xpm / "xpm_misc_device.c"),
        "xpm_region": (types,),
        "cs_info": (types,),
    }


def check_layout(name, text):
    # Only the flat declarations in the release sources are supported. Do not
    # silently choose one of several conditional definitions or build a module.
    text = re.sub(r"/\*.*?\*/|//[^\n]*", " ", text, flags=re.S)
    records = re.findall(rf"\bstruct\s+{name}\s*\{{[^{{}}#]*\}}\s*;", text)
    if len(records) != 1:
        return "missing" if not records else "ambiguous"
    size, fields = LAYOUTS[name]
    # A field can occupy tail padding without changing sizeof or any offset.
    members = records[0].split("{", 1)[1].split("}", 1)[0]
    if members.count(";") != len(fields) or "," in members:
        return "mismatch"
    requests = REQUESTS.get(name, {})
    checks = [PREAMBLE]
    defines = list(requests)
    if name == "xpm_config":
        defines.append("MAX_OWNERID_LEN")
    for macro in defines:
        lines = re.findall(rf"^[ \t]*#define[ \t]+{macro}[ \t]+.+$", text, re.M)
        if len(lines) != 1:
            return "missing" if not lines else "ambiguous"
        checks.append(lines[0])
    checks.append(records[0])
    checks.append(f'_Static_assert(sizeof(struct {name}) == {size}, "size");')
    for field, offset, width in fields:
        checks.append(f'_Static_assert(__builtin_offsetof(struct {name}, {field}) == {offset}, "offset");')
        if width:
            checks.append(f'_Static_assert(sizeof(((struct {name} *)0)->{field}) == {width}, "width");')
        elif not re.search(rf"\b{field}\s*\[\s*\]\s*;", records[0]):
            return "mismatch"
    for macro, word in requests.items():
        checks.append(f'_Static_assert({macro} == {word}U, "request");')
    result = subprocess.run(
        ["clang", "--target=aarch64-linux-gnu", "-std=c11", "-ffreestanding", "-nostdinc",
         "-I", str(ROOT / "include/uapi"), "-ferror-limit=1", "-fsyntax-only", "-x", "c", "-"],
        input="\n".join(checks) + "\n", text=True, capture_output=True, timeout=10,
    )
    if not result.returncode:
        return "matches"
    return "mismatch" if "static assertion failed" in result.stderr else "compile-error"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--kernel", type=Path, default=ROOT)
    parser.add_argument("--common-modules", type=Path, help="separate OpenHarmony common-modules tree")
    args = parser.parse_args()
    if not shutil.which("clang"):
        parser.error("clang is required for ARM64 layout checks")
    print("scope=arm64-declarations-only")
    passed = True
    for name, paths in sources(args.kernel, args.common_modules).items():
        try:
            result = check_layout(name, "\n".join(path.read_text() for path in paths))
        except FileNotFoundError:
            result = "missing"
        except (OSError, UnicodeError, subprocess.TimeoutExpired):
            result = "unavailable"
        print(f"{name}={result}")
        passed &= result == "matches"
    return 0 if passed else 2


if __name__ == "__main__":
    sys.exit(main())
