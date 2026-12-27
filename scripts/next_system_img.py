#!/usr/bin/env python3
"""Create an offline, init-config-only system image with a boot marker."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_IMAGE = ROOT.parent / "images/backup/NOH-204.1.0.73/system.img"
DEFAULT_OUTPUT = ROOT.parent / "images/test/NOH-204.1.0.73-system-bootprobe.img"
INIT_CFG = "/system/etc/init.cfg"
MARKER_DIR = "/data/bootprobe"
MARKER_FILE = MARKER_DIR + "/system-init-ready"
MARKER_VALUE = "system-init-post-fs-data-v1"


def run(args, *, input_text=None, check=True, timeout=120):
    return subprocess.run(
        args, input=input_text, text=True, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, check=check, timeout=timeout,
    )


def debugfs(image, command, *, check=True, writable=False):
    mode = ["-w"] if writable else []
    result = run(["debugfs", *mode, "-R", command, str(image)], check=False)
    if check and result.returncode:
        raise RuntimeError("debugfs operation failed")
    return result


def read_file(image, path):
    result = subprocess.run(
        ["debugfs", "-R", "cat " + path, str(image)],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False, timeout=120,
    )
    if result.returncode or not result.stdout:
        raise RuntimeError("cannot read required init config")
    return result.stdout


def regular_inode_info(image, path):
    result = debugfs(image, "stat " + path, check=False)
    text = result.stdout + result.stderr
    match = re.search(r"Inode: ([0-9]+)\s+Type: regular\s+Mode:\s+([0-7]+)", text)
    if result.returncode or not match:
        raise RuntimeError("init config is absent or not a regular file")
    xattr_match = re.search(
        r'(?m)^\s*security\.selinux \(\d+\) = "([^"]+)', text
    )
    if not xattr_match:
        raise RuntimeError("init config SELinux label is missing")
    label = xattr_match.group(1).split("\\000", 1)[0]
    return int(match.group(1)), int(match.group(2), 8), label


def check_system_image(image):
    fsck = run(["e2fsck", "-fn", str(image)], check=False, timeout=300)
    if fsck.returncode != 0:
        raise RuntimeError("source system image does not pass read-only ext4 check")
    data = read_file(image, INIT_CFG)
    try:
        config = json.loads(data)
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise RuntimeError("native init config is not valid JSON") from exc
    jobs = config.get("jobs")
    if not isinstance(jobs, list):
        raise RuntimeError("native init config has no jobs list")
    job = next((x for x in jobs if isinstance(x, dict) and x.get("name") == "post-fs-data"), None)
    if job is None or not isinstance(job.get("cmds"), list):
        raise RuntimeError("post-fs-data job is unavailable")
    inode, mode, label = regular_inode_info(image, INIT_CFG)
    return data, config, inode, mode, label


def build_config(original):
    parsed_original = json.loads(original)
    config = json.loads(original)
    job = next(x for x in config["jobs"] if isinstance(x, dict) and x.get("name") == "post-fs-data")
    cmds = job["cmds"]
    if any(isinstance(x, str) and (MARKER_DIR in x or MARKER_FILE in x) for x in cmds):
        raise RuntimeError("bootprobe marker already exists in init config")

    # The native init command vocabulary is used; no shell or arbitrary binary runs.
    cmds.extend([
        "mkdir " + MARKER_DIR + " 0700 root root",
        "write " + MARKER_FILE + " " + MARKER_VALUE,
        "chmod 0600 " + MARKER_FILE,
        "chown root root " + MARKER_DIR,
        "setparam persist.bootprobe.system_init post_fs_data_seen",
    ])
    return (json.dumps(config, ensure_ascii=True, indent=4) + "\n").encode()


def set_xattr(image, path, label):
    result = run(
        ["debugfs", "-w", "-R", "ea_set " + path + " security.selinux " + label,
         str(image)], check=False,
    )
    # debugfs returns a nonzero process status only for command parser/fatal errors.
    if result.returncode:
        raise RuntimeError("failed to set init config SELinux label")


def verify(base, candidate, expected_config, expected_size):
    if candidate.stat().st_size != expected_size:
        raise RuntimeError("candidate image size changed")
    data = read_file(candidate, INIT_CFG)
    try:
        actual_config = json.loads(data)
        wanted_config = json.loads(expected_config)
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise RuntimeError("candidate init config is not valid JSON") from exc
    if actual_config != wanted_config:
        raise RuntimeError(
            "candidate init config semantic mismatch (expected_bytes=" +
            str(len(expected_config)) + ", actual_bytes=" + str(len(data)) +
            ", expected_sha256=" + hashlib.sha256(expected_config).hexdigest() +
            ", actual_sha256=" + hashlib.sha256(data).hexdigest() + ")"
        )
    _, mode, label = regular_inode_info(candidate, INIT_CFG)
    if mode != 0o500:
        raise RuntimeError("candidate init config mode changed")
    if label != "u:object_r:system_etc_file:s0":
        raise RuntimeError("candidate init config SELinux label changed")
    check = run(["e2fsck", "-fn", str(candidate)], check=False, timeout=300)
    if check.returncode != 0:
        raise RuntimeError("candidate system image fails read-only ext4 check")
    if candidate.resolve() == base.resolve():
        raise RuntimeError("candidate path resolves to the base image")


def create(base, output):
    if output.exists():
        raise RuntimeError("refusing to overwrite an existing candidate")
    original, _, _, old_mode, label = check_system_image(base)
    patched = build_config(original)
    work_dir = Path(tempfile.mkdtemp(prefix="next-system-bootprobe-", dir=ROOT.parent / ".tmp"))
    temp_image = work_dir / "system.img"
    try:
        shutil.copyfile(base, temp_image)
        fd, host_config = tempfile.mkstemp(prefix="init-cfg-", dir=work_dir)
        with os.fdopen(fd, "wb") as stream:
            stream.write(patched)
        debugfs(temp_image, "rm " + INIT_CFG, writable=True)
        debugfs(temp_image, "write " + host_config + " " + INIT_CFG, writable=True)
        debugfs(temp_image, "set_inode_field " + INIT_CFG + " mode 0" + format(0o100000 | old_mode, "o"), writable=True)
        set_xattr(temp_image, INIT_CFG, label)
        verify(base, temp_image, patched, base.stat().st_size)

        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("xb") as stream:
            with temp_image.open("rb") as source:
                shutil.copyfileobj(source, stream, 1024 * 1024)
        os.chmod(output, 0o600)
        verify(base, output, patched, base.stat().st_size)
    except Exception:
        if output.exists() and output.stat().st_size != base.stat().st_size:
            output.unlink()
        raise
    finally:
        shutil.rmtree(work_dir)

    print("mode=offline-only")
    print("candidate=" + str(output))
    print("base_bytes=" + str(base.stat().st_size))
    print("candidate_bytes=" + str(output.stat().st_size))
    print("base_sha256=" + hashlib.sha256(base.read_bytes()).hexdigest())
    print("candidate_sha256=" + hashlib.sha256(output.read_bytes()).hexdigest())
    print("init_job=post-fs-data")
    print("marker_path=" + MARKER_FILE)
    print("marker_payload=" + MARKER_VALUE)
    print("shell_or_extra_service=not-added")
    print("device_write=not-performed")


def verify_only(base, candidate):
    original, _, _, _, _ = check_system_image(base)
    expected = build_config(original)
    verify(base, candidate, expected, base.stat().st_size)
    print("candidate_verify=pass")
    print("candidate_bytes=" + str(candidate.stat().st_size))
    print("candidate_sha256=" + hashlib.sha256(candidate.read_bytes()).hexdigest())
    print("device_write=not-performed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", type=Path, default=DEFAULT_IMAGE)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    if not args.base.is_file():
        raise SystemExit("source system image is absent")
    try:
        if args.verify:
            verify_only(args.base, args.output)
        else:
            create(args.base, args.output)
    except (OSError, RuntimeError, subprocess.TimeoutExpired) as exc:
        raise SystemExit(type(exc).__name__ + ": " + str(exc)) from exc


if __name__ == "__main__":
    sys.exit(main())
