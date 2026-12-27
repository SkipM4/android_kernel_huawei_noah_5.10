#!/usr/bin/env python3
"""Read-only preflight for preparing (not flashing) a NEXT kernel test."""

import argparse
import gzip
import hashlib
import re
import shutil
import struct
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_FIRMWARE = ROOT.parent / "images/backup/NOH-204.1.0.73/boot.img"
DEFAULT_OUTPUT = ROOT / "out/ohos"
REQUIRED_CONFIG = (
    "CONFIG_ANDROID_BINDER_IPC=y",
    'CONFIG_ANDROID_BINDER_DEVICES="binder,hwbinder,vndbinder"',
    "CONFIG_ACCESS_TOKENID=y",
    "CONFIG_BINDER_SENDER_INFO=y",
    "CONFIG_HISI_BALONG_MODEM=y",
    "CONFIG_HISI_DUMMY_KO=y",
    "CONFIG_TZDRIVER_OHOS=y",
    "CONFIG_CONFIGFS_FS=y",
    # The board's /data uses hw_f2fs. HMDFS persists user.hmdfs.perm there.
    "CONFIG_HW_F2FS_FS=y",
    "CONFIG_F2FS_FS_XATTR=y",
    "CONFIG_HMDFS_FS=y",
    "CONFIG_SHARE_FS=y",
    "CONFIG_DMABUF_HEAPS=y",
    "CONFIG_ION_OHOS_SYSTEM_HEAP=y",
    "CONFIG_ION_SYSTEM_HEAP=y",
    "CONFIG_ION_CMA_HEAP=y",
    "CONFIG_ZONE_MEDIA_OPT=y",
    "CONFIG_NEXT_USB_FALLBACK=y",
    # The charger creates the Type-C child; the OEM adapter forwards its
    # attach events to DWC3 before the pending HDC gadget can bind.
    "CONFIG_SCHARGER_V600_TYPEC_CHILD=y",
    "CONFIG_VENDOR_USB_TYPEC=y",
    "CONFIG_TCPC_CLASS=y",
    "CONFIG_HISI_TCPC_HI6526=y",
    "CONFIG_CONTEXTHUB_PD=y",
    "CONFIG_CHIP_COMBOPHY=y",
    "CONFIG_CHIP_USB_PD_RETRY=y",
    "CONFIG_USB_DWC3_CHIP=y",
    "CONFIG_USB_DWC3_DUAL_ROLE=y",
    "CONFIG_USB_CONFIGFS_OHOS=y",
    "CONFIG_USB_CONFIGFS_F_FS=y",
)
KNOWN_MISSING_CONFIG = (
    "CONFIG_SECURITY_CODE_SIGN",
    "CONFIG_SECURITY_XPM",
    "CONFIG_HMDFS_FS_PERMISSION",
    "CONFIG_HMDFS_FS_ENCRYPTION",
)
TYPEC_INITCALLS = (
    ("hisi_typec_init", "4"),
    ("oem_typec_init", "4s"),
    ("hi6526_init", "6"),
    ("hisi_tcpc_init", "7s"),
)


def run_tool(name):
    return shutil.which(name) is not None


def linked_symbols(symbol_map, required, initcalls=()):
    entries = {"_" + name + level: name for name, level in initcalls}
    wanted = required.union(entries.values())
    symbols = {}
    with symbol_map.open(encoding="ascii", errors="replace") as stream:
        for line in stream:
            fields = line.split()
            if len(fields) != 3:
                continue
            address, _, symbol = fields
            if entries and symbol.startswith("__initcall__kmod_"):
                for suffix, name in entries.items():
                    if symbol.endswith(suffix):
                        symbol = "slot:" + name
                        break
                else:
                    continue
            elif symbol not in wanted:
                continue
            if symbol in symbols or not re.fullmatch(r"[0-9a-fA-F]{1,16}", address):
                raise ValueError("invalid or ambiguous symbol")
            symbols[symbol] = int(address, 16)
    return symbols


def hmdfs_mount_error(raw, symbol_map):
    """Check the linked ARM64 match_token table, not unrelated strings in Image."""
    try:
        symbols = linked_symbols(symbol_map, {"_text", "hmdfs_tokens"})
        base = symbols["_text"]
        offset = symbols["hmdfs_tokens"] - base
    except OSError:
        return "System.map is absent or unreadable"
    except (ValueError, KeyError):
        return "incomplete or ambiguous HMDFS symbols"

    # OptionsToString always emits ra_pages. The third (cloud disk) mount
    # uses a separate flag instead of the first two mounts' cloud_dir/merge.
    required = {b"local_dst=%s", b"user_id=%s", b"ra_pages=%s", b"cache_dir=%s",
                b"cloud_dir=%s", b"merge", b"cloud_disk"}
    # One int, four bytes of padding, and a linked pointer. Both known
    # implementations have fewer than 16 entries including the NULL sentinel.
    entry = struct.Struct("<i4xQ")
    for _ in range(32):
        if offset % 8 or not 0 <= offset <= len(raw) - entry.size:
            return "invalid HMDFS mount table layout"
        _, pointer = entry.unpack_from(raw, offset)
        if not pointer:
            if required:
                return "missing HMDFS mount options: " + ", ".join(x.decode() for x in sorted(required))
            return None
        start = pointer - base
        if not 0 <= start < len(raw):
            return "invalid HMDFS mount option pointer"
        end = raw.find(b"\0", start, start + 64)
        if end <= start:
            return "invalid HMDFS mount option string"
        required.discard(bytes(raw[start:end]))
        offset += entry.size
    return "unterminated HMDFS mount table"


def typec_init_error(raw, symbol_map):
    """Check this ARM64 profile's linked initcall order and early adapter storage."""
    required = {"_text", "__initcall_start", "__initcall_end", "__bss_start", "__bss_stop",
                "boot_adapter_ops"}
    try:
        symbols = linked_symbols(symbol_map, required, TYPEC_INITCALLS)
    except OSError:
        return "System.map is absent or unreadable"
    except ValueError:
        return "invalid or ambiguous Type-C symbols"

    try:
        first = symbols["__initcall_start"]
        end = symbols["__initcall_end"]
        for name, _ in TYPEC_INITCALLS:
            slot = symbols["slot:" + name]
            offset = slot - symbols["_text"]
            if slot < first or slot + 4 > end or slot % 4 or not 0 <= offset <= len(raw) - 4:
                return "unexpected Type-C initcall layout"
            # PREL32 entries are signed offsets from the slot, not from _text.
            if slot + struct.unpack_from("<i", raw, offset)[0] != symbols[name]:
                return "Type-C initcall target differs from System.map"
            first = slot + 4
        adapter = symbols.get("boot_adapter_ops", -1)
        if adapter % 8 or adapter < symbols["__bss_start"] or adapter + 8 > symbols["__bss_stop"]:
            return "no early Type-C adapter storage before charger probe"
    except KeyError:
        return "incomplete Type-C initcall table"
    return None


def check_kernel(out):
    config_path = out / ".config"
    image_path = out / "arch/arm64/boot/Image.gz"
    if not config_path.is_file() or not image_path.is_file():
        return ["FAIL: expected ohos .config and Image.gz are absent"], None

    config = config_path.read_text(errors="replace").splitlines()
    missing = [item for item in REQUIRED_CONFIG if item not in config]
    for item in missing:
        print("FAIL: required config is missing: " + item.split("=", 1)[0])

    unavailable = []
    for item in KNOWN_MISSING_CONFIG:
        if item + "=y" not in config:
            unavailable.append(item)
            print("BLOCK: platform interface is not enabled: " + item)

    payload = image_path.read_bytes()
    digest = hashlib.sha256(payload).hexdigest()
    try:
        raw = gzip.decompress(payload)
    except (OSError, EOFError):
        print("FAIL: kernel image is not a valid gzip stream")
        return ["invalid gzip image"], digest

    arm64_magic = raw[56:60] if len(raw) >= 60 else b""
    print("candidate_image_bytes=" + str(len(payload)))
    print("candidate_sha256=" + digest)
    print("arm64_image_header=" + ("valid" if arm64_magic == b"ARMd" else "invalid"))
    if arm64_magic != b"ARMd":
        print("FAIL: decompressed image lacks the ARM64 Image header")
        missing.append("ARM64 image header")
    elif "CONFIG_SCHARGER_V600_TYPEC_CHILD=y" in config:
        problem = typec_init_error(raw, out / "System.map")
        if problem:
            print("FAIL: " + problem)
            missing.append("Type-C adapter initialization")
        else:
            print("typec_init_layout=matches")

    if arm64_magic == b"ARMd" and "CONFIG_HMDFS_FS=y" in config:
        problem = hmdfs_mount_error(raw, out / "System.map")
        if problem:
            print("BLOCK: " + problem)
            unavailable.append("HMDFS mount options")
        else:
            print("hmdfs_mount_options=present")

    version = re.search(rb"Linux version ([^\x00\s]+)", raw)
    if version:
        print("kernel_release=" + version.group(1).decode("ascii", errors="replace"))
    else:
        print("FAIL: kernel release string not found in image")
        missing.append("kernel release string")

    start = raw.find(b"IKCFG_ST")
    end = raw.find(b"IKCFG_ED", start + 8) if start >= 0 else -1
    if start < 0 or end < 0:
        print("FAIL: embedded kernel config markers are absent")
        missing.append("embedded config")
    else:
        try:
            embedded = gzip.decompress(raw[start + 8:end])
        except (OSError, EOFError):
            print("FAIL: embedded kernel config cannot be decompressed")
            missing.append("embedded config")
        else:
            if embedded != config_path.read_bytes():
                print("FAIL: embedded config differs from the selected build config")
                missing.append("embedded config mismatch")
            else:
                print("embedded_config=matches")

    if not (out / "vmlinux").is_file():
        missing.append("vmlinux")
        print("FAIL: matching vmlinux is absent")
    if not (out / "Module.symvers").is_file():
        missing.append("Module.symvers")
        print("FAIL: matching Module.symvers is absent")

    blockers = []
    if unavailable:
        blockers.append("NEXT platform dependencies are absent")
    if missing:
        blockers.append("candidate artifact checks failed")
    return blockers, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--firmware", type=Path, default=DEFAULT_FIRMWARE)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    blockers = []
    print("mode=read-only-preflight")
    print("device_access=disabled")
    print("flash_or_push=not-performed")

    image = args.firmware
    if not image.is_file():
        print("BLOCK: matching firmware boot partition is absent")
        blockers.append("matching firmware boot partition missing")
    else:
        size = image.stat().st_size
        with image.open("rb") as stream:
            magic = stream.read(8)
        print("firmware_partition_bytes=" + str(size))
        print("firmware_container_magic=" + magic.decode("ascii", errors="replace"))
        if magic != b"ANDROID!":
            if magic == b"HARMONY!":
                print("INFO: local HARMONY structural packer is available; vendor signing is still required")
            else:
                print("BLOCK: partition is neither Android boot.img nor the known HARMONY! container")
                blockers.append("unsupported firmware boot container")
        if size > 0 and size % (1024 * 1024) != 0:
            print("WARN: partition size is not MiB-aligned; obtain vendor layout metadata")

    if image.is_file() and magic == b"ANDROID!":
        if not run_tool("unpack_bootimg") or not run_tool("mkbootimg"):
            print("BLOCK: Android boot image tools are unavailable")
            blockers.append("boot image tools missing")

    if not run_tool("avbtool"):
        print("BLOCK: AVB tooling is unavailable")
        blockers.append("AVB tooling missing")
    else:
        print("avbtool=available")

    kernel_blockers, _ = check_kernel(args.out)
    blockers.extend(kernel_blockers)

    print("rollback_image=not-verified")
    blockers.append("rollback image has not been independently verified")
    print("test_readiness=BLOCKED" if blockers else "test_readiness=PRECHECK_ONLY")
    print("blocker_count=" + str(len(blockers)))
    return 2 if blockers else 0


if __name__ == "__main__":
    sys.exit(main())
