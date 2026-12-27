#!/usr/bin/env python3
"""Summarize bounded NEXT boot records without printing raw device data."""

import argparse
import base64
import binascii
import gzip
import io
import os
import re
import subprocess
import sys
import tempfile
import time
import zlib
from collections import Counter
from pathlib import Path

from next_boot import gzip_payload, load_container


DEFAULT_HDC = Path(__file__).resolve().parents[2] / ".tmp/hdc-src/hdc"
USB_KEY = re.compile(r"[a-zA-Z0-9][\w.-]*", re.ASCII)
SOURCES = (
    ("pstore_dmesg", "/sys/fs/pstore/dmesg-ramoops-0", 16),
    ("pstore_console", "/sys/fs/pstore/console-ramoops-0", 16),
    ("bootfail_info", "/dev/block/by-name/bootfail_info", 32),
)
BLOCK_SIZE = 65536
LIVE_LIMIT = 2 * 1024 * 1024
LIVE_SERVICES = ("foundation", "render_service", "allocator_host", "composer_host")
HMDFS_ROOTS = ("account", "non_account", "cloud")
LIVE_FLAGS = (
    "typec_bound", "tcpc_bound", "udc_present", "ffs_ready", "boot_completed",
    "system_heap", "hmdfs_mounted", "sharefs_mounted", "camera_daemon_running",
    "data_user_xattr", "sharefs_root", *(f"hmdfs_{name}_root" for name in HMDFS_ROOTS),
    *(name + "_running" for name in LIVE_SERVICES),
)
# A bind of a subtree also appears in /proc/mounts. Match mountinfo fields 4
# and 5 (root, target) and the filesystem after the optional fields instead.
# Keep mount paths, account numbers and option values on the device.
LIVE_STORAGE = (
    'for fs in hmdfs sharefs; do grep -q "^[^ ]* [^ ]* $fs " /proc/mounts && echo "${fs}_mounted"; done; '
    "grep -Eq '^[^ ]+ /data f2fs ([^ ,]+,)*user_xattr(,| )' /proc/mounts && echo data_user_xattr; "
    'rootfs() { grep -Eq "^[0-9]+ [0-9]+ [0-9]+:[0-9]+ / $1 .* - $2 " /proc/self/mountinfo; }; '
    f"for view in {' '.join(HMDFS_ROOTS)}; do "
    'rootfs "/mnt/hmdfs/[0-9]+/$view" hmdfs && echo "hmdfs_${view}_root"; done; '
    "rootfs '/mnt/share/[0-9]+' sharefs && echo sharefs_root; "
)
# One shell session keeps the running version and volatile log together. Only
# fixed observations, never device paths or parameter values, enter the header.
LIVE_COMMAND = (
    "(head -c 1024 /proc/version || echo unavailable; "
    "for d in /sys/bus/platform/drivers/hisi-usb-typec/*/of_node; do "
    "[ -d \"$d\" ] && echo typec_bound && break; done; "
    "for d in /sys/bus/platform/drivers/hisi_tcpc/*/of_node; do "
    "[ -d \"$d\" ] && echo tcpc_bound && break; done; "
    "for d in /sys/class/udc/*; do [ -d \"$d\" ] && echo udc_present && break; done; "
    "param get sys.usb.ffs.ready | grep -Eq '^1[[:space:]]*$' && echo ffs_ready; "
    "param get bootevent.boot.completed | grep -Eq '^true[[:space:]]*$' && echo boot_completed; "
    "[ -c /dev/dma_heap/system_heap ] && echo system_heap; "
    f"{LIVE_STORAGE}"
    "pidof CameraDaemon >/dev/null && echo camera_daemon_running; "
    f"for s in {' '.join(LIVE_SERVICES)}; do pidof \"$s\" >/dev/null && echo \"${{s}}_running\"; done; "
    "echo :log:; "
    f"(dmesg || echo :read-error:) | tail -c {LIVE_LIMIT}) 2>/dev/null | base64 && echo :end:"
)
HILOG_DIR = "/data/log/hilog"
HILOG_NAME = re.compile(rb"hilog_kmsg\.[0-9][0-9.-]{0,95}\.gz")
HILOG_BLOCKS = 24
HILOG_UNPACKED = 8 * 1024 * 1024
HILOG_MAX_FILES = 100
HILOG_CLOCK = rb"\d\d-\d\d \d\d:\d\d:\d\d\.\d{3}"
HILOG_NOTICE = re.compile(HILOG_CLOCK + rb" HiLog[^\[\r\n]{1,96}\r?\n")
HILOG_STAMP = re.compile(rb"(" + HILOG_CLOCK + rb") <\d{1,2}> \[ *(\d{1,8})\.(\d{6})\] ")
BANNER = re.compile(rb"Linux version (\S+) [^\n\x00]{1,512}? #(\d+) [^\n\x00]{1,256}")
CPU_BUILD = re.compile(rb"\bCPU: [^\n\x00]{1,512}? (\d+\.\d+\.\d+\S*) #(\d+)\b")
# hilog prepends time and task fields to printk messages, but not to the
# raw console records. Require a complete line for either format.
SAMPLE = re.compile(rb"(?:^NEXTBOOT1|\bramoops: NEXTKMSG1) "
                    rb"([0-9a-f]{8}) (\d{1,19}) ([0-9a-f]{8})\r?\n", re.M)
# Wire order: enum next_boot_event in include/linux/next_boot.h.
EVENTS = (
    "pch_return", "isp_probed", "isp_request", "isp_powered", "isp_error",
    "gadget_created", "hdc_ready", "hdc_error", "udc_present", "udc_probe",
    "udc_error", "udc_bound", "usb_connected", "usb_configured",
    "typec_probe", "typec_pd_ready", "tcpc_notifier", "typec_sink",
    "ram_console", "tcpc_start", "dwc3_connect", "dwc3_peripheral",
    "dwc3_charge_only", "radio_defaults", "radio_complete", "radio_cmd_error",
    "tcpc_error", "isp_time", "isp_pool_ready", "isp_pool_error",
    "usb_fallback", "usb_trial_armed",
)

# Init also prints these keys when starting timers or waiting for services.
# Count only the set requests, which do not include the parameter value.
PARAM_SET = (rb"\[PARAM\]\[INFO\]\[\w{1,64}\.\w{1,4}:\d+\]Handle set param "
             rb"msgId \d+ pid \d+ key: ")
INIT_SET = re.compile(PARAM_SET + rb"bootevent\.([a-z._]{1,48})\r?$", re.M)
BOOT_KEYS = ("samgr.ready", "appspawn.started", "appfwk.ready", "account.ready",
             "wms.fullscreen.ready", "lockscreen.ready", "bootanimation.finished", "boot.completed")
INIT_ERROR = rb"\[Init\]\[ERROR\]\[\w{1,64}\.\w{1,4}:\d+\]"
CHILD_EXIT = INIT_ERROR + rb"Child process "
KEY_ENABLE_EXIT = CHILD_EXIT + rb"key_enable\(pid \d+\) exit with "
SERVICE_START = rb"\[Init\]\[INFO\]\[init_common_service\.c:\d+\]Service info "
SERVICE_DIR = INIT_ERROR + rb"Create directory '/data/service/[^'\r\n]{1,256}' failed, err="
PMIC_VBUS = rb"\[I/huawei_usb_vbus\] "
TCPC_STAGES = ("pd", "alloc", "client", "revision", "dt", "device", "alert", "start")
TCPC_INIT = rb"\binitcall hisi_tcpc_init(?:\+0x[0-9a-f]{1,16}/0x[0-9a-f]{1,16})? returned "
TYPEC_PD = rb"\[oem_typec\] \[oem_typec_register_pd_dpm\]"
PD_LOG = rb"\[I/huawei_pd\] "
PHY_LOG = rb"\[COMBOPHY_FUNC\]"
USB_QUEUE = rb"\[USB3\]\[chip_usb_queue_event\]"
HMDFS_MOUNT_ERROR = rb"\bStorageDaemon: \[[\w.]+:\d+\] failed to mount hmdfs, err "

PATTERNS = {
    "panic": re.compile(rb"Kernel panic - not syncing|kernel panic", re.I),
    "oops": re.compile(rb"Internal error: Oops:|\bBUG:\s|\bOops:", re.I),
    "null_deref": re.compile(rb"Unable to handle kernel NULL pointer", re.I),
    "mount_failure": re.compile(rb"failed to mount|cannot mount root|mount.{0,40}fail|fstab.{0,40}fail", re.I),
    "tee_open_denied": re.compile(rb"\btc_client_open: teec auth failed, ret -?\d+\r?$", re.M),
    "storage_init_error": re.compile(rb"\bInit user el storage dir failed\r?$", re.M),
    "storage_policy_set": re.compile(rb"\bSet user \d+ el policy success\r?$", re.M),
    "service_dir_enokey": re.compile(SERVICE_DIR + rb"126\.\r?$", re.M),
    "service_dir_enoent": re.compile(SERVICE_DIR + rb"2\.\r?$", re.M),
    "hmdfs_appid_store": re.compile(rb"\bhmdfs: hmdfs_appid_store\(\) store bundle id\r?$", re.M),
    "hmdfs_cache_warning": re.compile(rb"\bhmdfs: hmdfs_parse_options\(\) no cache_dir for "
                                      rb"(?:offline stash|dentry cache)\r?$", re.M),
    "hmdfs_mount_error": re.compile(HMDFS_MOUNT_ERROR + rb"[1-9]\d*\r?$", re.M),
    "hmdfs_mount_einval": re.compile(HMDFS_MOUNT_ERROR + rb"22\r?$", re.M),
    "sharefs_missing": re.compile(INIT_ERROR + rb"Failed to change owner for /config/sharefs, err 2\.\r?$", re.M),
    "sharefs_ready": re.compile(rb"\bsharefs: configfs ready\r?$", re.M),
    "sharefs_first_store": re.compile(rb"\bsharefs: first appid stored\r?$", re.M),
    "sharefs_appid_store": re.compile(rb"\bsharefs: sharefs_appid_store\(\) store bundle id\r?$", re.M),
    "sharefs_mount": re.compile(rb"\bsharefs: mounted(?: on top of |\r?$)", re.M),
    "code_sign_service_start": re.compile(SERVICE_START + rb"local_code_sign\(pid \d+\) started\r?$", re.M),
    # key_enable can exit normally even without the kernel certificate hooks.
    "key_enable_exit_zero": re.compile(KEY_ENABLE_EXIT + rb"code : 0\r?$", re.M),
    "key_enable_exit_error": re.compile(KEY_ENABLE_EXIT + rb"(?:code : -?|signal : )[1-9]\d*\r?$", re.M),
    "code_sign_kernel_marker": re.compile(rb"\[[A-Za-z]+/code_sign_kernel\]"),
    "cert_insert_marker": re.compile(rb"\[[IEWD]/code_sign_kernel\]cert_chain_insert: "),
    "cert_verify_marker": re.compile(rb"\[[IEWD]/code_sign_kernel\]code_sign_verify_certchain: "),
    "xpm_kernel_marker": re.compile(rb"\[[A-Za-z]+/xpm_kernel\]"),
    "xpm_report_error": re.compile(rb"\[E/xpm_kernel\]xpm_report_event: "),
    "module_failure": re.compile(rb"ko module no found|module.{0,60}(fail|not found)|insmod.{0,60}fail", re.I),
    "service_failure": re.compile(rb"appspawn.{0,40}(fail|error)|samgr.{0,40}(fail|error)|foundation.{0,40}(fail|error)", re.I),
    "bootfail": re.compile(rb"boot.?fail|bootfail", re.I),
    "verification_failure": re.compile(rb"avb.{0,40}fail|verity.{0,40}fail|signature.{0,40}fail", re.I),
    "watchdog": re.compile(rb"watchdog|hung task|hard lockup|soft lockup", re.I),
    "pch_return": re.compile(rb"PCH: first F2FS mount hook returned"),
    "pmu_clock_on": re.compile(rb"enable 32K clk success", re.I),
    "isp_probe_failure": re.compile(rb"hisp_device_probe fail", re.I),
    "isp_firmware_boot": re.compile(rb"Booting fw image isp_fw\.elf\b"),
    "system_heap_register_failure": re.compile(rb"\[ION: \]system_heap registration failed: -\d+\r?$", re.M),
    "isp_time_rejected": re.compile(rb"\[CAMERA\]ERROR: invalid IOCTL CMD\(0xc01841c7\)\r?$", re.M),
    "camera_abort": re.compile(CHILD_EXIT + rb"CameraDaemon\(pid \d+\) exit with signal : 6\r?$", re.M),
    "telephony_segv": re.compile(CHILD_EXIT + rb"telephony_sa\(pid \d+\) exit with signal : 11\r?$", re.M),
    "foundation_sigkill": re.compile(CHILD_EXIT + rb"foundation\(pid \d+\) exit with signal : 9\r?$", re.M),
    "accountmgr_sigkill": re.compile(CHILD_EXIT + rb"accountmgr\(pid \d+\) exit with signal : 9\r?$", re.M),
    "render_service_exit_zero": re.compile(CHILD_EXIT + rb"render_service\(pid \d+\) exit with code : 0\r?$", re.M),
    "appspawn_exit_zero": re.compile(CHILD_EXIT + rb"appspawn\(pid \d+\) exit with code : 0\r?$", re.M),
    **{name + "_start": re.compile(SERVICE_START + name.encode("ascii") + rb"\(pid \d+\) started\r?$", re.M)
       for name in ("foundation", "accountmgr", "render_service", "appspawn", "key_enable")},
    "charger_probe_marker": re.compile(rb"\bhi6526_probe\b"),
    # These interrupts can reach a worker that intentionally does not drive USB.
    "vbus_boot_high": re.compile(PMIC_VBUS + rb"hisi_usb_vbus_probe: vbus high, issue a charger connect event\r?$", re.M),
    "vbus_connect_irq": re.compile(PMIC_VBUS + rb"charger_connect_interrupt: start\r?$", re.M),
    "vbus_disconnect_irq": re.compile(PMIC_VBUS + rb"charger_disconnect_interrupt: start\r?$", re.M),
    **{f"vbus_{action}_disabled": re.compile(PMIC_VBUS + rb"vbus_" + action.encode("ascii") +
                                            rb"_work: pmic_vbus not enabled, end\r?$", re.M)
       for action in ("connect", "disconnect")},
    # A platform driver can register successfully without a matching device.
    "pd_dpm_probe_end": re.compile(PD_LOG + rb"pd_dpm_probe end\r?$", re.M),
    "tcpc_driver_registered": re.compile(TCPC_INIT + rb"0 after (\d{1,10}) usecs\r?$", re.M),
    "tcpc_driver_error": re.compile(TCPC_INIT + rb"-[1-9]\d{0,3} after \d{1,10} usecs\r?$", re.M),
    "tcpc_probe_marker": re.compile(rb"\bhisi_tcpc_probe\b"),
    "tcpc_probe_enter": re.compile(rb"\[hisi_tcpc_probe\]\+\r?$", re.M),
    **{f"tcpc_probe_{stage}_error": re.compile(rb"\bNEXT USB: TCPC " + stage.encode("ascii") +
                                              rb" result=-[1-9]\d{0,3}\r?$", re.M)
       for stage in TCPC_STAGES},
    "tcpc_pd_busy": re.compile(rb"\bNEXT USB: TCPC pd result=-16\r?$", re.M),
    "typec_child_failure": re.compile(rb"failed to register Type-C child"),
    "typec_ops_unavailable": re.compile(rb"\[usb_typec\]typec or ops is null\r?$", re.M),
    "typec_adapter_init_error": re.compile(rb"\[oem_typec\] \[_oem_typec_init\]May not hipd\r?$", re.M),
    "typec_adapter_missing": re.compile(rb"adapter typec is not ready"),
    "typec_pd_enter": re.compile(TYPEC_PD + rb"\+\r?$", re.M),
    "typec_pd_complete": re.compile(TYPEC_PD + rb"-\r?$", re.M),
    "typec_pd_ops_error": re.compile(TYPEC_PD + rb"Need not hisi pd\r?$", re.M),
    "typec_pd_protocol_error": re.compile(TYPEC_PD + rb"pd protocol register failed\r?$", re.M),
    "tcpc_pd_registered": re.compile(rb"\[I/pd_protocol\] \d+:scharger_v600 ops register ok\r?$", re.M),
    "tcpc_vbus_check": re.compile(rb"\bhisi_usb_vbus_init: vbus_status [01]\r?$", re.M),
    "pd_sink": re.compile(PD_LOG + rb"pd_dpm_handle_pe_event ATTACHED_SINK(?:\\x0[dD])?\r?$", re.M),
    "typec_attach": re.compile(rb"\bpd_dpm_report_device_attach\b"),
    "pd_queue_full": re.compile(PD_LOG + rb"pd_dpm_put_combphy_pd_event Buffer is full\r?$", re.M),
    "phy_connect_request": re.compile(PHY_LOG + rb"pd_event_notify: IRQ\[TCA_IRQ_HPD_IN\]MODEcur\[TCPC_\w{1,28}\]"
                                      rb"new\[TCPC_USB31_CONNECTED\]DEV\[TCA_CHARGER_CONNECT_EVENT\]ORIEN\[[01]\]\r?$", re.M),
    "phy_connect_complete": re.compile(PHY_LOG + rb"combophy_event_complete: event TCA_CHARGER_CONNECT_EVENT, "
                                       rb"mode TCPC_USB31_CONNECTED, orien [01]\r?$", re.M),
    "phy_event_timeout": re.compile(PHY_LOG + rb"combophy_event_watchdog: timeout for handle event\r?$", re.M),
    # The driver prints event: before it tries to insert the event into the FIFO.
    "usb_connect_attempt": re.compile(USB_QUEUE + rb"event: CHARGER_CONNECT\r?$", re.M),
    "usb_connect_busy": re.compile(USB_QUEUE + rb"usb_otg_event can't enqueue event:0\r?$", re.M),
    "usb_connect_rejected": re.compile(USB_QUEUE + rb"last event: \[\w{1,48}\], event \[CHARGER_CONNECT\] "
                                       rb"was rejected\.\r?$", re.M),
    "usb_attach_event": re.compile(rb"\bhandle_event\b.{0,40}\bCHARGER_CONNECT\r?$", re.M),
    "usb_device_mode": re.compile(rb"\busb status: OFF -> DEVICE\r?$", re.M),
    "ffs_ready_request": re.compile(PARAM_SET + rb"sys\.usb\.ffs\.ready\r?$", re.M),
    "udc_write_busy": re.compile(INIT_ERROR + rb"[^\r\n]{0,32}write to file /config/usb_gadget/g1/UDC "
                                 rb"failed: 16\r?$", re.M),
    "hdc_ready": re.compile(rb"NEXT USB: HDC ready result=0\b"),
    "hdc_ready_failure": re.compile(rb"NEXT USB: HDC ready result=-\d+\b"),
    "udc_pending": re.compile(rb"udc-core: .{0,128}to list of pending drivers"),
    "udc_probe": re.compile(rb"NEXT USB: UDC probe result=0\b"),
    "udc_probe_failure": re.compile(rb"NEXT USB: UDC probe result=-\d+\b"),
    "usb_connected": re.compile(rb"USB_STATE=CONNECTED\b"),
    "usb_configured": re.compile(rb"USB_STATE=CONFIGURED\b"),
    "radio_defaults": re.compile(rb"HI1105 platform defaults accepted\b"),
    "radio_download_complete": re.compile(rb"\bfirmware_download_hi1105\b.{0,90}finish download firmware\b"),
    "radio_download_failure": re.compile(rb"\bfirmware_download_hi1105\b.{0,90}download firmware fail"),
}


def boot_banner(path):
    data, size, page = load_container(path)
    image = gzip_payload(data[page:page + size], "candidate kernel")
    matches = list(BANNER.finditer(image))
    if len(matches) != 1:
        raise SystemExit("Expected a single Linux banner in the boot image")
    return matches[0].group(), matches[0].groups()


def list_targets(hdc, timeout):
    result = subprocess.run([hdc, "list", "targets", "-v"], capture_output=True,
                            timeout=timeout)
    if result.returncode:
        raise OSError("HDC target list unavailable")
    # Status is the third field. The display name can contain status words.
    rows = (line.split(None, 3) for line in result.stdout.splitlines())
    return [(os.fsdecode(row[0]), row[1], row[2]) for row in rows if len(row) >= 3]


def connected_target(hdc, requested, timeout):
    targets = [key for key, _, status in list_targets(hdc, timeout)
               if status == b"Connected" and (requested is None or key == requested)]
    if len(targets) == 1 and targets[0] != "any":
        return targets[0]
    raise SystemExit("Select exactly one connected HDC target")


def usb_connected(rows, target):
    matches = [(transport, state) for key, transport, state in rows if key == target]
    if not matches:
        return False
    if len(matches) != 1 or matches[0][0] != b"USB" or matches[0][1] == b"Unauthorized":
        raise SystemExit("USB target is ambiguous, unauthorized or changed transport")
    return matches[0][1] == b"Connected"


def wait_usb(hdc, requested, timeout, seconds):
    deadline = time.monotonic() + seconds
    rows = list_targets(hdc, min(timeout, seconds))
    # Pin before waiting. Never adopt the first new device after a reboot.
    targets = [key for key, transport, _ in rows if transport == b"USB"
               and (requested is None or key == requested)]
    if len(targets) != 1 or targets[0] == "any" or not USB_KEY.fullmatch(targets[0]):
        raise SystemExit("Select exactly one known USB target before waiting")
    target = targets[0]
    print("usb_target_pinned=yes", flush=True)
    while time.monotonic() < deadline:
        if usb_connected(rows, target):
            print("usb_target_connected=yes", flush=True)
            return target
        time.sleep(max(0, min(2, deadline - time.monotonic())))
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            break
        rows = list_targets(hdc, min(timeout, remaining))
    print("usb_wait_timeout=yes")
    return None


def hdc_shell(hdc, target, cmd, timeout, guard_usb):
    def check():
        if guard_usb and not usb_connected(list_targets(hdc, timeout), target):
            raise SystemExit("USB target disconnected during capture")

    check()
    result = subprocess.run([hdc, "-t", target, "shell", cmd], capture_output=True,
                            timeout=timeout)
    check()
    return result


def decode_reply(result, limit):
    # HDC shell is a text transport. A terminator distinguishes a completed
    # read from a disconnect on a valid base64 boundary.
    encoded = b"".join(result.stdout.split())
    if result.returncode or not encoded.endswith(b":end:") or len(encoded) - 5 > 4 * ((limit + 2) // 3):
        return None
    try:
        data = base64.b64decode(encoded[:-5], validate=True)
    except binascii.Error:
        return None
    return data if 0 < len(data) <= limit else None


def read_remote(hdc, target, source, blocks, timeout, *, guard_usb=False):
    cmd = (f"(dd if={source} bs={BLOCK_SIZE} count={blocks} 2>/dev/null || echo :read-error:) "
           "| base64 && echo :end:")
    result = hdc_shell(hdc, target, cmd, timeout, guard_usb)
    data = decode_reply(result, BLOCK_SIZE * blocks)
    return None if data and data.endswith(b":read-error:\n") else data


def capture_live(args, target, candidate):
    result = hdc_shell(args.hdc, target, LIVE_COMMAND, args.timeout, guard_usb=True)
    payload = decode_reply(result, LIVE_LIMIT + 2048)
    header, separator, log = (payload or b"").partition(b"\n:log:\n")
    if not separator or len(header) > 2048 or len(log) > LIVE_LIMIT:
        print("live_capture=incomplete")
        return False
    version, _, flags = header.partition(b"\n")
    seen = set(flags.splitlines())
    match = version == candidate[0]
    status = "yes" if match else "no" if BANNER.fullmatch(version) else "unknown"
    print(f"live_version_matches_candidate={status}")
    for name in LIVE_FLAGS:
        print(f"live_{name}_seen={int(name.encode('ascii') in seen)}")
    if len(log) == LIVE_LIMIT:
        # The first line of a full tail can start in the middle of a message.
        log = log.partition(b"\n")[2]
    if not log or log.endswith(b":read-error:\n"):
        print("live_dmesg=absent_or_inaccessible")
        return False
    summarize("live_dmesg", log, candidate if match else None)
    return True


def hilog_sources(hdc, target, timeout, limit, *, guard_usb=False):
    cmd = (f"cd {HILOG_DIR} && ls -t hilog_kmsg.*.gz 2>/dev/null "
           f"| head -n {HILOG_MAX_FILES}")
    result = hdc_shell(hdc, target, cmd, timeout, guard_usb)
    if result.returncode:
        return []
    # Only these basenames can enter the remote dd command. Never echo them.
    names = dict.fromkeys(line for line in result.stdout.splitlines()
                          if HILOG_NAME.fullmatch(line))
    return [f"{HILOG_DIR}/{name.decode('ascii')}" for name in list(names)[:limit]]


def unpack_hilog(data):
    if not data or len(data) > HILOG_BLOCKS * BLOCK_SIZE:
        return None
    try:
        with gzip.GzipFile(fileobj=io.BytesIO(data)) as stream:
            plain = stream.read(HILOG_UNPACKED + 1)
    except (OSError, EOFError, zlib.error):
        return None
    return plain if 0 < len(plain) <= HILOG_UNPACKED else None


def save_snapshot(directory, filename, data):
    fd = os.open(directory / filename, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "wb") as stream:
        stream.write(data)


def hilog_window(data, allow_header=False):
    """Require complete kmsg lines and nondecreasing wall and boot clocks."""
    if not data.endswith(b"\n"):
        return None
    first = last = None
    for index, line in enumerate(io.BytesIO(data)):
        stamp = HILOG_STAMP.match(line)
        if not stamp:
            # The first file of a boot can begin with a hilog notice.
            if allow_header and index == 0 and HILOG_NOTICE.fullmatch(line):
                continue
            return None
        current = (stamp[1], int(stamp[2]) * 1_000_000 + int(stamp[3]))
        if last and (current[0] < last[0] or current[1] < last[1]):
            return None
        first = first or current
        last = current
    if first and last[1] > first[1]:
        return first, last
    return None


def adjacent_gap(older, newer, candidate, tag):
    """A rotation hint, never independent evidence of a kernel build."""
    banner, build = candidate
    banners = older.count(b"Linux version ")
    if banners > 1 or banners != older.count(banner):
        return None
    if any(value != build for value in CPU_BUILD.findall(older)):
        return None
    samples = older.count(b"NEXTBOOT1") + older.count(b"NEXTKMSG1")
    if samples != sum(m[1] == tag for m in SAMPLE.finditer(older)):
        return None
    for marker in (b"Booting Linux", b"Starting kernel", b"Freeing unused kernel",
                   b"Run /init as init process", b"init first stage"):
        if marker in newer or older.count(marker) > 1:
            return None
    if any(marker in newer for marker in (b"CPU:", b"Linux version ", b"NEXTBOOT1", b"NEXTKMSG1")):
        return None
    left = hilog_window(older, allow_header=True)
    right = hilog_window(newer)
    if left and right and left[1][0] == right[0][0]:
        gap = right[0][1] - left[1][1]
        if 0 < gap < 1000:
            return gap
    return None


def scan_hilog(args, target, candidate, private):
    banner, build = candidate
    guard_usb = bool(args.live or args.wait_usb)
    tag = f"{zlib.crc32(banner):08x}".encode("ascii")
    scanned = matched = skipped = adjacent = 0
    newer = None
    if args.snapshot_dir:
        sources = [None] * args.hilog
    else:
        sources = hilog_sources(args.hdc, target, args.timeout, args.hilog, guard_usb=guard_usb)
    for index, source in enumerate(sources):
        # Newest first. Never bridge a missing, unreadable or matched file.
        neighbor, newer = newer, None
        label = f"hilog_kmsg_{index:03d}"
        filename = label + ".gz"
        if args.snapshot_dir:
            path = args.snapshot_dir / filename
            if not path.is_file():
                continue
            with path.open("rb") as stream:
                data = stream.read(HILOG_BLOCKS * BLOCK_SIZE + 1)
        else:
            try:
                data = read_remote(args.hdc, target, source, HILOG_BLOCKS, args.timeout,
                                   guard_usb=guard_usb)
            except subprocess.TimeoutExpired:
                if guard_usb:
                    raise
                print("hilog_timeout=yes")
                break
        plain = unpack_hilog(data)
        if plain is None:
            skipped += 1
            continue
        scanned += 1
        # Rotated files can span boots. A stage string or release alone is
        # insufficient, and even a matching CPU line does not date every event.
        if banner not in plain and build not in CPU_BUILD.findall(plain):
            if tag not in plain or not any(m[1] == tag for m in SAMPLE.finditer(plain)):
                if args.hilog_adjacent:
                    newer = plain
                continue
        matched += 1
        summarize(label, plain, candidate)
        if neighbor is not None:
            gap = adjacent_gap(plain, neighbor, candidate, tag)
            if gap is not None:
                adjacent += 1
                hint = f"hilog_adjacent_{index - 1:03d}"
                print(f"{hint}_after_rank={index}")
                print(f"{hint}_gap_us={gap}")
                summarize(hint, neighbor)
        if private:
            save_snapshot(private, filename, data)
    print(f"hilog_scanned={scanned}")
    print(f"hilog_skipped={skipped}")
    print(f"hilog_matched={matched}")
    if args.hilog_adjacent:
        print(f"hilog_adjacent_count={adjacent}")
    return matched


def first_uptime_ms(data, position):
    start = data.rfind(b"\n", 0, position) + 1
    stamp = HILOG_STAMP.match(data, start)
    if stamp:
        return int(stamp[2]) * 1000 + int(stamp[3]) // 1000
    return None


def summarize(name, data, candidate=None):
    print(name + "_bytes=" + str(len(data)))
    requests = Counter()
    positions = {}
    for match in INIT_SET.finditer(data):
        requests[match[1]] += 1
        positions.setdefault(match[1], match.start())
    for key in BOOT_KEYS:
        label = f"{name}_set_{key.replace('.', '_')}"
        raw = key.encode("ascii")
        print(f"{label}_count={requests[raw]}")
        if raw in positions:
            ms = first_uptime_ms(data, positions[raw])
            if ms is not None:
                print(f"{label}_first_ms={ms}")
    for label, pattern in PATTERNS.items():
        matches = pattern.finditer(data)
        first = next(matches, None)
        count = 1 + sum(1 for _ in matches) if first else 0
        print(f"{name}_{label}_count={count}")
        if first:
            if label == "tcpc_driver_registered":
                print(f"{name}_{label}_first_duration_us={int(first[1])}")
            ms = first_uptime_ms(data, first.start())
            if ms is not None:
                print(f"{name}_{label}_first_ms={ms}")
    print(name + "_kernel_release_marker_count=" + str(data.count(b"Linux version ")))
    samples = SAMPLE.findall(data)
    print(f"{name}_sample_count={len(samples)}")
    if candidate:
        # Panic handlers can reprint the banner *after* the fault. Report the
        # two sources of evidence separately, including mixed console rings.
        banner, build = candidate
        markers = CPU_BUILD.findall(data)
        matches = markers.count(build)
        print(name + "_candidate_banner_count=" + str(data.count(banner)))
        print(name + "_candidate_cpu_count=" + str(matches))
        print(name + "_other_cpu_count=" + str(len(markers) - matches))
        tag = zlib.crc32(banner)
        selected = [(int(seconds), int(bits, 16)) for key, seconds, bits in samples
                    if int(key, 16) == tag]
        print(f"{name}_candidate_sample_count={len(selected)}")
        print(f"{name}_other_sample_count={len(samples) - len(selected)}")
        if selected:
            # Each record is cumulative. Never OR events across separate boots.
            seconds, bits = selected[-1]
            print(f"{name}_candidate_last_sample_s={seconds}")
            for bit, event in enumerate(EVENTS):
                print(f"{name}_candidate_seen_{event}={(bits >> bit) & 1}")


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--hdc", type=Path, default=DEFAULT_HDC)
    parser.add_argument("--target", help="HDC connect key; never printed by this script")
    parser.add_argument("--timeout", type=int, default=30)
    parser.add_argument("--boot", type=Path, help="match build evidence to a HARMONY! image")
    parser.add_argument("--live", action="store_true",
                        help="first check running USB status and dmesg over USB; requires --boot, no snapshots")
    parser.add_argument("--hilog", type=int, metavar="N",
                        help="also check the newest N compressed kernel archives (1-100; requires --boot)")
    parser.add_argument("--hilog-adjacent", action="store_true",
                        help="separately count likely rotations without a build marker; never retain them")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--wait-usb", type=int, metavar="SECONDS",
                      help="pin one listed USB target and wait up to 3600 seconds; no snapshots")
    mode.add_argument("--keep-local", action="store_true",
                      help="retain raw snapshots in a new private temporary directory")
    mode.add_argument("--snapshot-dir", type=Path,
                      help="summarize previously retained snapshots without using HDC")
    args = parser.parse_args(argv)
    if not args.snapshot_dir and not args.hdc.is_file():
        raise SystemExit("HDC binary is unavailable")
    if args.timeout <= 0:
        raise SystemExit("Timeout must be positive")
    if args.wait_usb is not None and not 1 <= args.wait_usb <= 3600:
        raise SystemExit("--wait-usb requires 1 to 3600 seconds")
    if args.hilog is not None and (not args.boot or not 1 <= args.hilog <= HILOG_MAX_FILES):
        raise SystemExit("--hilog requires --boot and a file count from 1 to 100")
    if args.hilog_adjacent and not args.hilog:
        raise SystemExit("--hilog-adjacent requires --hilog")
    if args.live and (not args.boot or args.snapshot_dir or args.keep_local):
        raise SystemExit("--live requires --boot and cannot be used with snapshots")

    print("mode=offline" if args.snapshot_dir else "mode=read_only")
    print("device_write=not_performed")
    print("raw_log_output=disabled")
    captured = 0
    guard_usb = bool(args.live or args.wait_usb)
    target = private = None
    try:
        candidate = boot_banner(args.boot) if args.boot else None
        if args.wait_usb:
            target = wait_usb(args.hdc, args.target, args.timeout, args.wait_usb)
            if target is None:
                return 2
        elif not args.snapshot_dir:
            target = connected_target(args.hdc, args.target, args.timeout)
        if args.live:
            if not USB_KEY.fullmatch(target):
                raise SystemExit("Select exactly one known USB target for live capture")
            captured += capture_live(args, target, candidate)
        if args.keep_local:
            private = Path(tempfile.mkdtemp(prefix="next-hdc-diag-"))
            print("snapshot_dir=" + str(private))
        for label, source, blocks in SOURCES:
            filename = label + ".snapshot"
            if args.snapshot_dir:
                local = args.snapshot_dir / filename
                if not local.is_file():
                    continue
                with local.open("rb") as stream:
                    data = stream.read(BLOCK_SIZE * blocks)
            else:
                try:
                    data = read_remote(args.hdc, target, source, blocks, args.timeout,
                                       guard_usb=guard_usb)
                except subprocess.TimeoutExpired:
                    if guard_usb:
                        raise
                    print(label + "=timeout")
                    continue
            if not data:
                print(label + "=absent_or_inaccessible")
                continue
            summarize(label, data, candidate)
            captured += 1
            if args.keep_local:
                save_snapshot(private, filename, data)
        if args.hilog:
            captured += scan_hilog(args, target, candidate, private)
    except subprocess.TimeoutExpired:
        print("diagnostic_timeout=yes")
        return 2
    except OSError:
        print("diagnostic_io_error=yes")
        return 2
    return 0 if captured else 2


if __name__ == "__main__":
    sys.exit(main())
