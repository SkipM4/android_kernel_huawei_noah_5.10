#!/usr/bin/env python3
"""Offline regressions for NEXT boot record collection and attribution."""

import base64
import gzip
import io
import re
import struct
import subprocess
import tempfile
import unittest
import zlib
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

import next_hdc_diagnose as diag


class DiagnosticsTest(unittest.TestCase):
    def test_storage_summary_excludes_other_paths_and_intermediate_checks(self):
        prefix = b"[Init][ERROR][init.c:12]Create directory '/data/"
        data = (prefix + b"service/example/subdir' failed, err=126.\n" +
                prefix + b"service/example' failed, err=2.\r\n" +
                prefix + b"storage/example' failed, err=2.\n" +
                prefix + b"service/example' failed, err=22.\n" +
                b"check teecd path failed, ret 12345\n"
                b"tc_client_open: teec auth failed, ret 12345\n"
                b"Init user el storage dir failed\nSet user 45678 el policy success\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        result = stdout.getvalue()
        for label in ("tee_open_denied", "storage_init_error", "storage_policy_set",
                      "service_dir_enokey", "service_dir_enoent"):
            self.assertIn(f"test_{label}_count=1\n", result)
        for text in ("example", "/data/", "12345", "45678", "subdir"):
            self.assertNotIn(text, result)

    def test_hmdfs_cache_warnings_and_service_errors_are_distinct(self):
        failure = b"StorageDaemon: [Mount:20] failed to mount hmdfs, err "
        warning = b"hmdfs: hmdfs_parse_options() no cache_dir for "
        data = b"\n".join((failure + b"22\r", failure + b"2", failure + b"220",
                           failure + b"0", failure + b"22 trailing", b"Other" + failure + b"22",
                           failure.replace(b"hmdfs", b"sharefs") + b"22",
                           warning + b"dentry cache", warning + b"offline stash",
                           warning + b"private-source", b"hmdfs: hmdfs_do_load() No file path",
                           b"hmdfs: hmdfs_appid_store() store bundle id",
                           b"hmdfs: hmdfs_make_bitem() make bundle item = private-name",
                           b"sharefs: first appid stored"))
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        report = stdout.getvalue()
        for label, count in (("hmdfs_mount_error", 3), ("hmdfs_mount_einval", 1),
                             ("hmdfs_cache_warning", 2), ("hmdfs_appid_store", 1),
                             ("sharefs_first_store", 1), ("sharefs_mount", 0)):
            self.assertIn(f"test_{label}_count={count}\n", report)
        self.assertNotIn("private", report)

    def test_sharefs_and_kernel_markers_do_not_echo_names(self):
        error = b"[Init][ERROR][init_common_cmds.c:41]Failed to change owner for /config/sharefs"
        start = b"[Init][INFO][init_common_service.c:10]Service info local_code_sign"
        data = (error + b", err 2.\r\n" + error + b", err 22.\n" + error + b"/extra, err 2.\n" +
                start + b"(pid 34567) started\n" + start + b" already started\n"
                b"sharefs: configfs ready\nsharefs: sharefs_appid_store() store bundle id\n"
                b"sharefs: first appid stored\r\nsharefs: first appid stored_extra\n"
                b"sharefs: insert_appid_hash_entry() insert name = example.app\n"
                b"sharefs: mounted on top of /data/example type f2fs\n"
                b"sharefs: mounted\r\nsharefs: mounted_elsewhere\n"
                b"[INFO/xpm_kernel]example\n[ERROR/code_sign_kernel]example\n"
                b"local_code_sign xpm_kernel /config/sharefs code_sign_kernel\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        report = stdout.getvalue()
        for key in ("sharefs_missing", "sharefs_ready", "sharefs_first_store", "sharefs_appid_store",
                    "code_sign_service_start", "code_sign_kernel_marker", "xpm_kernel_marker"):
            self.assertIn(f"test_{key}_count=1\n", report)
        self.assertIn("test_sharefs_mount_count=2\n", report)
        for fragment in ("example", "34567", "/data/", "/config/", "local_code_sign", "[ERROR"):
            self.assertNotIn(fragment, report)

    def test_key_enable_exit_is_not_kernel_evidence(self):
        prefix = b"[Init][ERROR][init.c:15]Child process key_enable(pid 34567) exit with "
        lines = [b"[Init][INFO][init_common_service.c:20]Service info key_enable(pid 34567) started",
                 prefix + b"code : 0\r", prefix + b"code : 0 extra", prefix + b"signal : 0",
                 prefix + b"code : 11", prefix + b"code : -1", prefix + b"signal : 6",
                 prefix.replace(b"key_enable", b"key_enable_other") + b"code : 0",
                 b"cert_chain_insert: example", b"code_sign_verify_certchain: example"]
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", b"\n".join(lines))
        report = stdout.getvalue()
        self.assertIn("test_key_enable_start_count=1\n", report)
        self.assertIn("test_key_enable_exit_zero_count=1\n", report)
        self.assertIn("test_key_enable_exit_error_count=3\n", report)
        for marker in ("code_sign_service_start", "cert_insert_marker", "cert_verify_marker", "xpm_report_error"):
            self.assertIn(f"test_{marker}_count=0\n", report)
        self.assertNotIn("34567", report)

    def test_kernel_signing_markers_exclude_payloads_and_unrelated_tags(self):
        data = (b"[I/code_sign_kernel]cert_chain_insert: private-label\n"
                b"[I/code_sign_kernel]code_sign_verify_certchain: example\n"
                b"[E/code_sign_kernel]code_sign_verify_certchain: another-label\n"
                b"[I/code_sign_kernel]cert_chain_insert_other: example\n"
                b"[E/xpm_kernel]code_sign_verify_certchain: example\n"
                b"[I/xpm_kernel]xpm_report_event: example\n"
                b"[E/xpm_kernel]xpm_report_event: example\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        report = stdout.getvalue()
        self.assertIn("test_cert_insert_marker_count=1\n", report)
        self.assertIn("test_cert_verify_marker_count=2\n", report)
        self.assertIn("test_xpm_report_error_count=1\n", report)
        self.assertIn("test_key_enable_start_count=0\n", report)
        self.assertNotRegex(report, "label|example|cert_chain_insert|verify_certchain|xpm_report_event")

    def test_camera_progress_bits_are_independent(self):
        banner = b"test"
        for value, expected in ((0x08000000, (1, 0, 0)), (0x18000000, (1, 1, 0)),
                                (0x28000000, (1, 0, 1)), (0x38000000, (1, 1, 1))):
            data = f"NEXTBOOT1 {zlib.crc32(banner):08x} 21 {value:08x}\n".encode()
            stdout = io.StringIO()
            with redirect_stdout(stdout):
                diag.summarize("test", data, (banner, (b"5.10.276", b"19")))
            for event, bit in zip(("isp_time", "isp_pool_ready", "isp_pool_error"), expected):
                self.assertIn(f"test_candidate_seen_{event}={bit}\n", stdout.getvalue())

    def test_init_requests_not_timers_or_boot_success(self):
        prefix = b"[PARAM][INFO][param.c:32]Handle set param msgId 8 pid 12345 key: bootevent."
        data = (b"StartTimer wait bootevent.lockscreen.ready\n" + prefix + b"appfwk.ready\r\n" +
                prefix + b"bootanimation.finished\n" + prefix + b"account.ready\n" +
                prefix + b"account.ready\n" + prefix + b"unlisted.ready\n" +
                prefix + b"wms.fullscreen.ready failed\nbootevent.boot.completed=true\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        result = stdout.getvalue()
        for key, count in (("appfwk_ready", 1), ("account_ready", 2), ("bootanimation_finished", 1),
                           ("wms_fullscreen_ready", 0), ("lockscreen_ready", 0), ("boot_completed", 0)):
            self.assertIn(f"test_set_{key}_count={count}\n", result)
        for text in ("unlisted", "12345", "param.c", "=true"):
            self.assertNotIn(text, result)

    def test_specific_camera_and_telephony_failures(self):
        prefix = b"[Init][ERROR][service.c:41]Child process "
        data = (prefix + b"CameraDaemon(pid 12345) exit with signal : 6\n" +
                prefix + b"CameraDaemon(pid 12345) exit with signal : 9\n" +
                prefix + b"telephony_sa(pid 23456) exit with signal : 11\r\n" +
                prefix + b"telephony_sa(pid 23456) exit with code : 11\n" +
                prefix + b"unlisted(pid 23456) exit with signal : 6\n"
                b"[CAMERA]ERROR: invalid IOCTL CMD(0xc01841c7)\n"
                b"[CAMERA]ERROR: invalid IOCTL CMD(0x801041c7)\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        result = stdout.getvalue()
        for label in ("camera_abort", "telephony_segv", "isp_time_rejected"):
            self.assertIn(f"test_{label}_count=1\n", result)
        for text in ("12345", "23456", "unlisted", "IOCTL", "CameraDaemon"):
            self.assertNotIn(text, result)

    def test_sample_event_order(self):
        header = Path(__file__).resolve().parents[1] / "include/linux/next_boot.h"
        events = re.findall(r"^\s*NEXT_BOOT_(\w+),", header.read_text(), re.M)
        self.assertEqual(tuple(event.lower() for event in events), diag.EVENTS)
        self.assertLessEqual(len(events), 32)

    def test_quiet_boot_samples(self):
        banner = b"Linux version 5.10.276 (example) #13 SMP PREEMPT sample"
        tag = f"{zlib.crc32(banner):08x}".encode()
        prefix = b"NEXTBOOT1 " + tag + b" "
        data = (prefix + b"80 00003fff\n" + prefix + b"5 00000006\n" +
                prefix + b"17 00000b67\nNEXTBOOT1 00000000 44 00003fff\n" +
                b"partial " + prefix + b"27 00003fff\n" + prefix + b"28 00003fff")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data, (banner, (b"5.10.276", b"13")))
        result = stdout.getvalue()
        self.assertIn("test_sample_count=4\n", result)
        self.assertIn("test_candidate_sample_count=3\n", result)
        self.assertIn("test_candidate_last_sample_s=17\n", result)
        for name in ("pch_return", "isp_probed", "isp_request", "gadget_created",
                     "hdc_ready", "udc_present", "udc_probe", "udc_bound"):
            self.assertIn(f"test_candidate_seen_{name}=1\n", result)
        for name in ("isp_powered", "isp_error", "hdc_error", "udc_error",
                     "usb_connected", "usb_configured"):
            self.assertIn(f"test_candidate_seen_{name}=0\n", result)
        self.assertNotIn(tag.decode(), result)
        self.assertNotIn("NEXTBOOT1", result)

    def test_wrong_sample_build_does_not_report_stages(self):
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", b"NEXTBOOT1 00000000 101 00003fff\n",
                           (b"different", (b"5.10.276", b"12")))
        self.assertIn("test_candidate_sample_count=0\n", stdout.getvalue())
        self.assertNotIn("candidate_seen_", stdout.getvalue())

    def test_typec_sample_bits_are_appended(self):
        banner = b"Linux version 5.10.276 (example) #15 SMP"
        data = f"NEXTBOOT1 {zlib.crc32(banner):08x} 14 0003c000\n".encode()
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data, (banner, (b"5.10.276", b"15")))
        for event in ("typec_probe", "typec_pd_ready", "tcpc_notifier", "typec_sink"):
            self.assertIn(f"test_candidate_seen_{event}=1\n", stdout.getvalue())
        self.assertIn("test_candidate_seen_usb_configured=0\n", stdout.getvalue())

    def test_usb_trial_armed_does_not_imply_restart(self):
        banner = b"trial"
        tag = f"{zlib.crc32(banner):08x}"
        for bits, armed, restart in (("20000240", 0, 0), ("80000240", 1, 0),
                                     ("c0000240", 1, 1), ("80003b40", 1, 0)):
            with self.subTest(bits=bits):
                stdout = io.StringIO()
                sample = f"ramoops: NEXTKMSG1 {tag} 106 {bits}\n".encode()
                with redirect_stdout(stdout):
                    diag.summarize("trial", sample, (banner, (b"5.10.276", b"21")))
                report = stdout.getvalue()
                for event, value in (("usb_trial_armed", armed), ("usb_fallback", restart),
                                     ("hdc_ready", 1), ("udc_probe", 1),
                                     ("isp_pool_error", int(bits == "20000240")),
                                     ("usb_configured", int(bits == "80003b40"))):
                    self.assertIn(f"trial_candidate_seen_{event}={value}\n", report)
                self.assertNotIn(tag, report)
                self.assertNotIn(bits, report)

    def test_hilog_without_panic_or_banner(self):
        banner = b"Linux version 5.10.276 (example) #18 SMP"
        tag = f"{zlib.crc32(banner):08x}".encode()
        prefix = b"<6> [18.000000] -;[task]ramoops: NEXTKMSG1 "
        record = prefix + tag + b" 18 01b80000\r\n"
        other = prefix + b"00000000 100 07ffffff\n"
        mixed = (prefix + tag + b" 90 07ffffff\n" + record + other +
                 b"HI1105 platform defaults accepted\n"
                 b"[firmware_download_hi1105]finish download firmware\n")
        invalid = (b"unrelated " + tag + b"\n" + other + record.rstrip() + b" extra\n" +
                   record.replace(b"ramoops:", b"other:") + record.rstrip())
        stdout = io.StringIO()
        with tempfile.TemporaryDirectory() as tmp, redirect_stdout(stdout), \
                patch.object(diag, "boot_banner", return_value=(banner, (b"5.10.276", b"18"))), \
                patch.object(subprocess, "run") as run:
            for index, data in enumerate((invalid, mixed)):
                (Path(tmp) / f"hilog_kmsg_{index:03d}.gz").write_bytes(gzip.compress(data))
            args = ["--boot", "trial.img", "--snapshot-dir", tmp, "--hilog"]
            self.assertEqual(diag.main(args + ["1"]), 2)
            self.assertEqual(diag.main(args + ["2"]), 0)
            run.assert_not_called()
        output = stdout.getvalue()
        for line in ("candidate_banner_count=0", "candidate_cpu_count=0", "candidate_sample_count=2",
                     "other_sample_count=1", "candidate_last_sample_s=18", "radio_defaults_count=1",
                     "radio_download_complete_count=1"):
            self.assertIn(f"hilog_kmsg_001_{line}\n", output)
        for event in ("tcpc_start", "dwc3_connect", "dwc3_peripheral", "radio_defaults", "radio_complete"):
            self.assertIn(f"hilog_kmsg_001_candidate_seen_{event}=1\n", output)
        for event in ("ram_console", "dwc3_charge_only", "radio_cmd_error", "tcpc_error"):
            self.assertIn(f"hilog_kmsg_001_candidate_seen_{event}=0\n", output)
        for text in ("hilog_kmsg_000", "NEXTKMSG1", "task", tag.decode()):
            self.assertNotIn(text, output)

    def test_failed_tcpc_and_radio_are_not_successes(self):
        banner = b"test"
        data = f"ramoops: NEXTKMSG1 {zlib.crc32(banner):08x} 20 06400000\n".encode()
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data, (banner, (b"5.10.276", b"18")))
        for event in ("dwc3_charge_only", "radio_cmd_error", "tcpc_error"):
            self.assertIn(f"test_candidate_seen_{event}=1\n", stdout.getvalue())
        for event in ("dwc3_peripheral", "radio_complete", "tcpc_start"):
            self.assertIn(f"test_candidate_seen_{event}=0\n", stdout.getvalue())

    def test_tcpc_probe_stages_and_busy_skip(self):
        source = (Path(__file__).resolve().parents[1] / "platform_source/basicplatform/drivers/usb/"
                  "usb-typec/hisi-tcpc/hisi-tcpc.c")
        stages = re.findall(r'hisi_tcpc_probe_error\("(\w+)",', source.read_text())
        self.assertCountEqual(stages, diag.TCPC_STAGES)
        data = b"".join(f"NEXT USB: TCPC {stage} result=-5\n".encode() for stage in stages)
        data += (b"NEXT USB: TCPC pd result=-16\r\nNEXT USB: TCPC pd result=0\n"
                 b"NEXT USB: TCPC alert result=-16\nNEXT USB: TCPC start result=-1 extra\n"
                 b"NEXT USB: TCPC other result=-5\nNEXT USB: TCPC pd result=-12345\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        result = stdout.getvalue()
        for stage in stages:
            count = 2 if stage in ("pd", "alert") else 1
            self.assertIn(f"test_tcpc_probe_{stage}_error_count={count}\n", result)
        self.assertIn("test_tcpc_pd_busy_count=1\n", result)
        self.assertIn("test_tcpc_pd_registered_count=0\n", result)
        for value in ("NEXT USB", "other", "result=", "12345"):
            self.assertNotIn(value, result)

    def test_late_banner_and_mixed_builds(self):
        banner = b"Linux version 5.10.276 (build) #11 SMP PREEMPT sample"
        image = gzip.compress(bytes(56) + b"ARMd" + banner + b"\n\0")
        header = bytearray(4096)
        struct.pack_into("<8sI", header, 0, b"HARMONY!", len(image))
        struct.pack_into("<I", header, 36, len(header))
        record = (b"CPU: 1 PID: 1 Comm: example 5.10.276 #10\n"
                  b"CPU: 2 PID: 2 Comm: example 5.10.276 #11\n"
                  b"Kernel panic - not syncing: example\n" + banner + b"\n")
        stdout = io.StringIO()
        with tempfile.TemporaryDirectory() as tmp, redirect_stdout(stdout):
            path = Path(tmp) / "boot.img"
            path.write_bytes(header + image)
            (Path(tmp) / "pstore_console.snapshot").write_bytes(record)
            with patch.object(subprocess, "run") as run:
                self.assertEqual(diag.main(["--boot", str(path), "--snapshot-dir", tmp]), 0)
                run.assert_not_called()
        for key in ("panic", "candidate_banner", "candidate_cpu", "other_cpu"):
            self.assertIn(f"pstore_console_{key}_count=1\n", stdout.getvalue())
        self.assertNotIn("example", stdout.getvalue())
        self.assertNotIn("Linux version", stdout.getvalue())

    @patch.object(subprocess, "run")
    def test_target_selection(self, run):
        run.return_value.returncode = 0
        run.return_value.stdout = b"first USB Offline Connected\nsecond USB Connected\n"
        self.assertEqual(diag.connected_target("hdc", None, 3), "second")
        with self.assertRaises(SystemExit):
            diag.connected_target("hdc", "first", 3)
        run.return_value.stdout += b"third USB Connected\n"
        with self.assertRaises(SystemExit):
            diag.connected_target("hdc", None, 3)
        self.assertEqual(diag.connected_target("hdc", "third", 3), "third")

    def test_wait_usb_reconnect_and_capture(self):
        listed = [b"old-unit USB Offline Connected\n", b"other USB Connected\n",
                  b"old-unit USB Ready\n", b"old-unit USB Connected\nother USB Connected\n"]
        reads = []
        cpu = b"CPU: 1 PID: 2 Comm: example 5.10.276 #14\n"

        def reply(cmd, **kwargs):
            if cmd[1:] == ["list", "targets", "-v"]:
                value = listed.pop(0) if len(listed) > 1 else listed[0]
            else:
                self.assertEqual(len(listed), 1)
                self.assertEqual(cmd[1:4], ["-t", "old-unit", "shell"])
                reads.append(cmd[-1])
                if "ls -t" in cmd[-1]:
                    value = b"hilog_kmsg.1.gz\n"
                else:
                    raw = gzip.compress(cpu) if "hilog_kmsg" in cmd[-1] else cpu
                    value = base64.b64encode(raw) + b":end:\n"
            return subprocess.CompletedProcess([], 0, value)

        stdout = io.StringIO()
        with patch.object(subprocess, "run", side_effect=reply), redirect_stdout(stdout), \
                patch.object(diag.time, "sleep"), patch.object(tempfile, "mkdtemp") as save, \
                patch.object(diag, "boot_banner", return_value=(b"banner", (b"5.10.276", b"14"))):
            args = ["--hdc", __file__, "--wait-usb", "30", "--boot", "trial.img", "--hilog", "1"]
            self.assertEqual(diag.main(args), 0)
            save.assert_not_called()
        self.assertEqual(len(reads), len(diag.SOURCES) + 2)
        self.assertIn("usb_target_connected=yes", stdout.getvalue())
        self.assertIn("hilog_matched=1", stdout.getvalue())
        self.assertIn("pstore_console_candidate_cpu_count=1", stdout.getvalue())
        for word in ("old-unit", "other USB", "example", "CPU:", "hilog_kmsg.1.gz"):
            self.assertNotIn(word, stdout.getvalue())

    def test_wait_usb_requires_unambiguous_initial_target(self):
        for records in (b"[Empty]", b"unit TCP Connected", b"unit USB Unauthorized Connected",
                        b"any USB Connected", b"-t USB Connected", b"one USB Offline\ntwo USB Connected",
                        b"unit USB Connected\nunit TCP Connected", b"unit USB Connected\nunit USB Connected"):
            with self.subTest(records=records), patch.object(subprocess, "run") as run, \
                    redirect_stdout(io.StringIO()), self.assertRaises(SystemExit):
                run.return_value = subprocess.CompletedProcess([], 0, records)
                diag.main(["--hdc", __file__, "--wait-usb", "1"])
            self.assertEqual(run.call_count, 1)
            self.assertEqual(run.call_args.args[0][1:], ["list", "targets", "-v"])

    def test_wait_usb_deadline_no_reselection(self):
        clock = 0

        def sleep(seconds):
            nonlocal clock
            clock += seconds

        rows = [[("old-unit", b"USB", b"Offline")], [("replacement", b"USB", b"Connected")]]
        stdout = io.StringIO()
        with patch.object(diag.time, "monotonic", side_effect=lambda: clock), \
                patch.object(diag.time, "sleep", side_effect=sleep), \
                patch.object(diag, "list_targets", side_effect=rows) as targets, \
                patch.object(subprocess, "run") as run, redirect_stdout(stdout):
            self.assertEqual(diag.main(["--hdc", __file__, "--wait-usb", "3"]), 2)
            run.assert_not_called()
        self.assertEqual(clock, 3)
        self.assertEqual([call.args[-1] for call in targets.call_args_list], [3, 1])
        self.assertIn("usb_wait_timeout=yes", stdout.getvalue())

    def test_wait_usb_discards_read_across_disconnect(self):
        online = [("unit", b"USB", b"Connected")]
        for rows, calls in (([online, []], 0), ([online, online, []], 1),
                            ([online, online, [("unit", b"TCP", b"Connected")]], 1)):
            stdout = io.StringIO()
            with self.subTest(rows=rows), redirect_stdout(stdout), patch.object(subprocess, "run") as run, \
                    patch.object(diag, "list_targets", side_effect=rows), self.assertRaises(SystemExit):
                run.return_value = subprocess.CompletedProcess([], 0, b"YWJj:end:\n")
                diag.main(["--hdc", __file__, "--wait-usb", "5"])
            self.assertEqual(run.call_count, calls)
            self.assertNotIn("pstore_dmesg_bytes", stdout.getvalue())

    def test_wait_usb_stops_on_read_timeout(self):
        rows = [("unit", b"USB", b"Connected"), ("other", b"USB", b"Offline")]
        stdout = io.StringIO()
        with patch.object(diag, "list_targets", return_value=rows), redirect_stdout(stdout), \
                patch.object(subprocess, "run", side_effect=subprocess.TimeoutExpired("hdc", 1)) as run:
            self.assertEqual(diag.main(["--hdc", __file__, "--wait-usb", "3", "--target", "unit"]), 2)
        self.assertEqual(run.call_count, 1)
        self.assertIn("diagnostic_timeout=yes", stdout.getvalue())

    def test_wait_usb_limits_and_conflicting_modes(self):
        with patch.object(subprocess, "run") as run, patch("sys.stderr", io.StringIO()):
            for args in (["0"], ["3601"], ["30", "--keep-local"], ["30", "--snapshot-dir", "."]):
                with self.subTest(args=args), self.assertRaises(SystemExit):
                    diag.main(["--hdc", __file__, "--wait-usb"] + args)
            run.assert_not_called()

    def test_live_version_and_usb_status_are_separate_from_saved_logs(self):
        banner = b"Linux version 5.10.276 (example) #14 test"
        sample = b"ramoops: NEXTKMSG1 %08x 23 00000040\n" % zlib.crc32(banner)
        rows = [("unit", b"USB", b"Connected")]
        for version, expected in ((banner, "yes"), (banner + b" other", "no"), (b"unavailable", "unknown")):
            payload = (version + b"\ntypec_bound\nudc_present\nffs_ready\nexample\n:log:\n" +
                       sample + b"NEXT USB: HDC ready result=0\nexample\n")
            reply = subprocess.CompletedProcess([], 0, base64.b64encode(payload) + b"\r\n:end:\r\n")
            stdout = io.StringIO()
            with self.subTest(expected=expected), redirect_stdout(stdout), \
                    patch.object(diag, "list_targets", return_value=rows) as targets, \
                    patch.object(diag, "boot_banner", return_value=(banner, (b"5.10.276", b"14"))), \
                    patch.object(subprocess, "run", return_value=reply) as run, \
                    patch.object(diag, "read_remote", return_value=None) as read, \
                    patch.object(diag, "save_snapshot") as save:
                args = ["--hdc", __file__, "--live", "--boot", "trial.img", "--wait-usb", "5"]
                self.assertEqual(diag.main(args), 0)
                self.assertEqual(targets.call_count, 3)
                self.assertEqual(run.call_args.args[0][-1], diag.LIVE_COMMAND)
                self.assertTrue(all(call.kwargs["guard_usb"] for call in read.call_args_list))
                save.assert_not_called()
            report = stdout.getvalue()
            self.assertIn(f"live_version_matches_candidate={expected}\n", report)
            for flag in diag.LIVE_FLAGS:
                value = int(flag in ("typec_bound", "udc_present", "ffs_ready"))
                self.assertIn(f"live_{flag}_seen={value}\n", report)
            self.assertIn("live_dmesg_hdc_ready_count=1\n", report)
            self.assertEqual("live_dmesg_candidate_seen_hdc_ready=1\n" in report, expected == "yes")
            for text in ("example", "unit", "Linux version", "NEXTKMSG1"):
                self.assertNotIn(text, report)

    def test_live_unavailable_partial_and_excess_data(self):
        header = b"unavailable\nboot_completed\n:log:\n"
        banner = (b"unused", (b"5.10.276", b"14"))
        for data, terminator, valid_header in (
                (header, True, True), (header + b"partial:read-error:\n", True, True),
                (header + b"partial", False, False), (b"incomplete", True, False),
                (header + bytes(diag.LIVE_LIMIT + 1), True, False)):
            stdout = io.StringIO()
            reply = base64.b64encode(data) + (b":end:" if terminator else b"")
            with redirect_stdout(stdout), patch.object(diag, "hdc_shell") as shell:
                shell.return_value = subprocess.CompletedProcess([], 0, reply)
                self.assertFalse(diag.capture_live(unittest.mock.Mock(), "unit", banner))
            self.assertEqual("live_boot_completed_seen=1\n" in stdout.getvalue(), valid_header)
            self.assertNotIn("live_dmesg_bytes", stdout.getvalue())

    def test_live_boot_flag_does_not_imply_service_or_mount_health(self):
        banner = (b"Linux version 5.10.276 (example) #18 test", (b"5.10.276", b"18"))
        mock = (
            "param() { echo true; }; pidof() { "
            "case $1 in CameraDaemon|render_service|allocator_host) echo 12345;; *) return 1;; esac; }; "
            "dmesg() { echo '[ION: ]system_heap registration failed: -19'; }; "
        )
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "version").write_bytes(banner[0] + b"\n")
            (root / "self").mkdir()
            (root / "self/mountinfo").write_text("")
            cmd = (diag.LIVE_COMMAND.replace("/sys/", directory + "/")
                   .replace("/proc/", directory + "/"))
            for present in (False, True):
                (root / "mounts").write_text("hmdfs /private sharefs rw 0 0\n" if present else
                                             "sharefs /private hmdfs rw 0 0\n")
                node = "/dev/null" if present else str(root / "version")
                reply = subprocess.run(["sh", "-c", mock + cmd.replace("/dev/dma_heap/system_heap", node)],
                                       capture_output=True, check=True)
                self.assertNotIn(b"12345", base64.b64decode(reply.stdout.split(b":end:")[0]))
                stdout = io.StringIO()
                with redirect_stdout(stdout), patch.object(diag, "hdc_shell", return_value=reply):
                    self.assertTrue(diag.capture_live(unittest.mock.Mock(), "unit", banner))
                report = stdout.getvalue()
                for name in ("boot_completed", "camera_daemon_running", "render_service_running",
                             "allocator_host_running"):
                    self.assertIn(f"live_{name}_seen=1\n", report)
                for name in ("foundation_running", "composer_host_running"):
                    self.assertIn(f"live_{name}_seen=0\n", report)
                for name in ("system_heap", "sharefs_mounted"):
                    self.assertIn(f"live_{name}_seen={int(present)}\n", report)
                self.assertIn(f"live_hmdfs_mounted_seen={int(not present)}\n", report)
                self.assertIn("live_dmesg_system_heap_register_failure_count=1\n", report)
                self.assertNotIn("private", report)

    def test_storage_roots_are_not_inferred_from_subtrees_or_option_values(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "self").mkdir()
            mounts = root / "mounts"
            info = root / "self/mountinfo"
            cmd = diag.LIVE_STORAGE.replace("/proc/", directory + "/")

            def flags():
                reply = subprocess.run(["sh", "-c", cmd + "echo end"], capture_output=True,
                                       text=True, check=True)
                self.assertEqual(reply.stderr, "")
                self.assertNotIn("private", reply.stdout)
                self.assertNotIn("123", reply.stdout)
                return set(reply.stdout.splitlines())

            mounts.write_text("x /data f2fs rw,nouser_xattr,other=user_xattr 0 0\n"
                              "x /data/other f2fs rw,user_xattr 0 0\n"
                              "x /private hmdfs rw 0 0\nx /alias sharefs rw 0 0\n")
            info.write_text("1 2 0:1 /device_view /mnt/hmdfs/123/account rw - hmdfs x rw\n"
                            "2 3 0:1 / /mnt/hmdfs/123/cloud2 rw - hmdfs x rw\n"
                            "3 4 0:2 / /mnt/hmdfs/123/non_account rw - tmpfs hmdfs rw\n"
                            "4 5 0:3 /private /mnt/share/123 rw - sharefs x rw\n")
            views = {"end", "hmdfs_mounted", "sharefs_mounted"}
            self.assertEqual(flags(), views)

            mounts.write_text(mounts.read_text().replace("nouser_xattr", "user_xattr"))
            info.write_text("1 2 0:1 / /mnt/hmdfs/123/account rw shared:1 - hmdfs private rw\n"
                            "2 3 0:2 / /mnt/hmdfs/123/non_account rw - hmdfs x rw\n"
                            "3 4 0:3 / /mnt/share/123 rw - sharefs x rw\n")
            roots = views | {"hmdfs_account_root", "hmdfs_non_account_root", "sharefs_root", "data_user_xattr"}
            self.assertEqual(flags(), roots)
            info.write_text(info.read_text() + "4 5 0:4 / /mnt/hmdfs/123/cloud rw - hmdfs x rw\n")
            self.assertEqual(flags(), roots | {"hmdfs_cloud_root"})

    def test_live_requires_usb_and_discards_disconnected_read(self):
        online = [("unit", b"USB", b"Connected")]
        network = [("unit", b"TCP", b"Connected")]
        for rows, calls in (([[("-t", b"USB", b"Connected")]], 0),
                            ([network, network], 0), ([online, online, []], 1),
                            ([online, online, online, network], 1)):
            stdout = io.StringIO()
            with self.subTest(rows=rows), redirect_stdout(stdout), \
                    patch.object(diag, "boot_banner", return_value=(b"test", (b"5.10.276", b"14"))), \
                    patch.object(diag, "list_targets", side_effect=rows), \
                    patch.object(subprocess, "run") as run, self.assertRaises(SystemExit):
                run.return_value = subprocess.CompletedProcess([], 0, base64.b64encode(b"test\n:log:\na") + b":end:")
                diag.main(["--hdc", __file__, "--live", "--boot", "example"])
            self.assertEqual(run.call_count, calls)
            if len(rows) <= 3:
                self.assertNotIn("live_version", stdout.getvalue())

    def test_live_no_snapshots_or_unidentified_trial(self):
        with patch.object(subprocess, "run") as run:
            for extra in ([], ["--boot", "trial.img", "--keep-local"], ["--boot", "trial.img", "--snapshot-dir", "."]):
                with self.subTest(extra=extra), self.assertRaises(SystemExit):
                    diag.main(["--hdc", __file__, "--live"] + extra)
            run.assert_not_called()

    @patch.object(subprocess, "run")
    def test_transport(self, run):
        def read(reply):
            run.return_value = subprocess.CompletedProcess([], 0, reply)
            return diag.read_remote("hdc", "device", "/sys/fs/pstore/example", 1, 3)

        self.assertEqual(read(b"YWJj\r\nZA==\n:end:\r\n"), b"abcd")
        self.assertNotIn(" of=", run.call_args[0][0][-1])
        for reply in (b"YWJj", b"!!:end:", b":end:",
                      base64.b64encode(b"partial:read-error:\n") + b":end:",
                      base64.b64encode(bytes(diag.BLOCK_SIZE + 1)) + b":end:"):
            self.assertIsNone(read(reply))

    def test_gadget_events_are_distinct(self):
        record = (b"NEXT USB: HDC ready result=0\n"
                  b"NEXT USB: UDC probe result=-19\n"
                  b"NEXT USB: UDC probe result=0\nUSB_STATE=CONNECTED\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", record)
        self.assertIn("test_hdc_ready_count=1\n", stdout.getvalue())
        self.assertIn("test_hdc_ready_failure_count=0\n", stdout.getvalue())
        self.assertIn("test_udc_probe_count=1\n", stdout.getvalue())
        self.assertIn("test_udc_probe_failure_count=1\n", stdout.getvalue())
        self.assertIn("test_usb_configured_count=0\n", stdout.getvalue())

    def test_pd_request_and_queued_event_are_different(self):
        queue = b"[USB3][chip_usb_queue_event]"
        phy = b"[COMBOPHY_FUNC]"
        request = (phy + b"pd_event_notify: IRQ[TCA_IRQ_HPD_IN]MODEcur[TCPC_NC]"
                   b"new[TCPC_USB31_CONNECTED]DEV[TCA_CHARGER_CONNECT_EVENT]ORIEN[1]\n")
        complete = (phy + b"combophy_event_complete: event TCA_CHARGER_CONNECT_EVENT, "
                    b"mode TCPC_USB31_CONNECTED, orien 1\n")
        sink = b"[I/huawei_pd] pd_dpm_handle_pe_event ATTACHED_SINK"
        attempt = queue + b"event: CHARGER_CONNECT\n"
        failed = (sink + b"\\x0d\n" + request + attempt + queue + b"usb_otg_event can't enqueue event:0\n" +
                  queue + b"usb_otg_event can't enqueue event:1\n" +
                  queue + b"last event: [CHARGER_CONNECT], event [CHARGER_CONNECT] was rejected.\n" +
                  phy + b"combophy_event_watchdog: timeout for handle event\n" +
                  b"[I/huawei_pd] pd_dpm_put_combphy_pd_event Buffer is full\n" +
                  complete.replace(b"CONNECT_EVENT", b"DISCONNECT_EVENT"))
        accepted = (sink + b"\r\n" + request + attempt + b"[USB3][handle_event]type: CHARGER_CONNECT\n" +
                    complete + b"[USB3][start_device]usb status: OFF -> DEVICE\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("failed", failed)
            diag.summarize("accepted", accepted)
        report = stdout.getvalue()
        for label in ("pd_sink", "phy_connect_request", "usb_connect_attempt"):
            for trial in ("failed", "accepted"):
                self.assertIn(f"{trial}_{label}_count=1\n", report)
        for label in ("pd_queue_full", "usb_connect_busy", "usb_connect_rejected", "phy_event_timeout"):
            self.assertIn(f"failed_{label}_count=1\n", report)
            self.assertIn(f"accepted_{label}_count=0\n", report)
        for label in ("phy_connect_complete", "usb_attach_event", "usb_device_mode"):
            self.assertIn(f"failed_{label}_count=0\n", report)
            self.assertIn(f"accepted_{label}_count=1\n", report)
        self.assertNotIn("CHARGER_CONNECT", report)

    def test_busy_udc_write_can_follow_a_successful_request(self):
        busy = b"[Init][ERROR][cmds.c:42]write to file /config/usb_gadget/g1/UDC failed: 16\n"
        data = (b"[PARAM][INFO][param.c:2]Handle set param msgId 1 pid 2 key: sys.usb.ffs.ready\n"
                b"NEXT USB: UDC probe result=0\n" + busy + busy.replace(b"16", b"160") +
                busy.replace(b"g1", b"g2") + b"USB_STATE=CONFIGURED\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        for label in ("ffs_ready_request", "udc_write_busy", "usb_configured", "udc_probe"):
            self.assertIn(f"test_{label}_count=1\n", stdout.getvalue())
        self.assertIn("test_udc_probe_failure_count=0\n", stdout.getvalue())
        self.assertNotIn("/config/", stdout.getvalue())

    def test_typec_adapter_failure_differs_from_pd_registration_failure(self):
        adapter = (b"[usb_typec]typec or ops is null\n"
                   b"[oem_typec] [_oem_typec_init]May not hipd\r\n"
                   b"[hisi_tcpc_probe]+\n[ERR][usb_typec]adapter typec is not ready\n")
        pd = b"[oem_typec] [oem_typec_register_pd_dpm]"
        busy = b"NEXT USB: TCPC pd result=-16\n"
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("early", adapter)
            diag.summarize("ops", pd + b"+\n" + pd + b"Need not hisi pd\n" + busy)
            diag.summarize("protocol", pd + b"+\n" + pd + b"pd protocol register failed\n" + busy)
            diag.summarize("ready", pd + b"+\n" + pd + b"-\n" + pd + b"- incomplete\n")
        report = stdout.getvalue()
        for label, positive in (("typec_ops_unavailable", ("early",)), ("typec_adapter_init_error", ("early",)),
                                ("typec_adapter_missing", ("early",)), ("typec_pd_complete", ("ready",)),
                                ("typec_pd_enter", ("ops", "protocol", "ready")), ("tcpc_pd_busy", ("ops", "protocol")),
                                ("typec_pd_ops_error", ("ops",)), ("typec_pd_protocol_error", ("protocol",))):
            for stage in ("early", "ops", "protocol", "ready"):
                self.assertIn(f"{stage}_{label}_count={int(stage in positive)}\n", report)
        self.assertNotIn("[oem_typec]", report)

    def test_tcpc_registration_is_not_a_probe(self):
        init = b"initcall hisi_tcpc_init+0x0/0x40 returned "
        done = init + b"0 after 128 usecs\r\n"
        data = (b"[I/huawei_pd] pd_dpm_probe end\n" + done +
                b"initcall hisi_tcpc_init returned 0 after 4096 usecs\n" +
                b"initcall hisi_tcpc_init_extra returned 0 after 1 usecs\n" +
                init + b"0 after 12 usecs incomplete\n" +
                init + b"0 after 12345678901 usecs\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("driver", data)
            diag.summarize("device", b"[hisi_tcpc_probe]+\n[hisi_tcpc_probe]-\n" + done)
            diag.summarize("error", init + b"-16 after 50 usecs\n")
        report = stdout.getvalue()
        self.assertIn("driver_pd_dpm_probe_end_count=1\n", report)
        self.assertIn("driver_tcpc_driver_registered_count=2\n", report)
        self.assertIn("driver_tcpc_driver_registered_first_duration_us=128\n", report)
        self.assertIn("driver_tcpc_probe_enter_count=0\n", report)
        self.assertIn("device_tcpc_probe_enter_count=1\n", report)
        self.assertIn("device_tcpc_driver_registered_count=1\n", report)
        self.assertIn("error_tcpc_driver_error_count=1\n", report)
        self.assertIn("error_tcpc_driver_registered_count=0\n", report)
        self.assertNotIn("error_tcpc_driver_registered_first_duration_us", report)
        for word in ("hisi_tcpc", "0x40", "incomplete", "12345678901"):
            self.assertNotIn(word, report)

    def test_pmic_power_is_not_usb_attach(self):
        pmic = b"[I/huawei_usb_vbus] "
        data = (pmic + b"hisi_usb_vbus_probe: vbus high, issue a charger connect event\n" +
                pmic + b"charger_disconnect_interrupt: start\n" +
                pmic + b"charger_disconnect_interrupt: end\n" +
                pmic + b"vbus_disconnect_work: pmic_vbus not enabled, end\n" +
                pmic + b"charger_connect_interrupt: start\r\n" +
                pmic + b"charger_connect_interrupt: end\n" +
                pmic + b"vbus_connect_work: pmic_vbus not enabled, end\n" +
                b"[other] charger_connect_interrupt: start\n" +
                b"[I/fcp_protocol] 1:scharger_v600 ops register ok\n" +
                b"handle_event: type: CHARGER_CONNECT_EVENT\n" +
                b"handle_event: type: CHARGER_CONNECT ignored\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("power", data)
            diag.summarize("usb", data + b"[I/pd_protocol] 1:scharger_v600 ops register ok\r\n"
                           b"hisi_usb_vbus_init: vbus_status 1\n"
                           b"pd_dpm_report_device_attach: notify\n"
                           b"handle_event: type: CHARGER_CONNECT\n"
                           b"usb status: OFF -> DEVICE\n")
        report = stdout.getvalue()
        for prefix in ("power", "usb"):
            for event in ("boot_high", "connect_irq", "disconnect_irq", "connect_disabled", "disconnect_disabled"):
                self.assertIn(f"{prefix}_vbus_{event}_count=1\n", report)
            self.assertIn(f"{prefix}_usb_configured_count=0\n", report)
        for event in ("tcpc_pd_registered", "tcpc_vbus_check", "typec_attach", "usb_attach_event", "usb_device_mode"):
            self.assertIn(f"power_{event}_count=0\n", report)
            self.assertIn(f"usb_{event}_count=1\n", report)
        for word in ("scharger_v600", "huawei_usb_vbus", "CHARGER_CONNECT"):
            self.assertNotIn(word, report)

    @patch.object(subprocess, "run")
    def test_hilog_only_lists_kernel_archives(self, run):
        run.return_value = subprocess.CompletedProcess([], 0, (
            b"hilog_kmsg.9-2.1.gz\r\nhilog_kmsg.9-2.1.gz\nother.1.gz\n"
            b"hilog_kmsg.1;echo.gz\nhilog_kmsg.2/other.gz\nhilog_kmsg.7.gz\n"
            b"hilog_kmsg.6.gz\n"))
        self.assertEqual(diag.hilog_sources("hdc", "device", 2, 2), [
            "/data/log/hilog/hilog_kmsg.9-2.1.gz", "/data/log/hilog/hilog_kmsg.7.gz"])
        run.return_value.returncode = 1
        self.assertEqual(diag.hilog_sources("hdc", "device", 2, 2), [])

    def test_hilog_limits_and_corrupt_archive(self):
        data = gzip.compress(b"a" * 16)
        with patch.object(diag, "HILOG_UNPACKED", 16):
            self.assertEqual(diag.unpack_hilog(data), b"a" * 16)
            for bad in (None, b"", b"invalid", data[:-1], data + data,
                        gzip.compress(b"a" * 17), bytes(diag.HILOG_BLOCKS * diag.BLOCK_SIZE + 1)):
                self.assertIsNone(diag.unpack_hilog(bad))

    def test_service_exit_status_and_first_uptime(self):
        line = b"01-02 03:04:05.123 <12> [  39.918733] -;[Init]"
        child = line + b"[ERROR][service.c:20]Child process "
        info = line + b"[INFO][init_common_service.c:10]Service info "
        data = (child + b"foundation(pid 76543) exit with signal : 9\r\n" +
                child.replace(b"39.918733", b"41.021001") + b"foundation(pid 1) exit with signal : 9\n" +
                child + b"accountmgr(pid 76543) exit with signal : 9\n" +
                child + b"accountmgr(pid 76543) exit with code : 9\n" +
                child + b"render_service(pid 1) exit with code : 0\n" +
                child + b"appspawn(pid 2) exit with code : 0\n" +
                child + b"appspawn(pid 2) exit with code : 10\n" +
                info + b"appspawn(pid 2) started\n" + info + b"foundation(pid 3) started\n" +
                info + b"render_service(pid 4) started\n" + info + b"accountmgr(pid 5) started\n" +
                info + b"accountmgr(pid 6) already started\n" +
                line + b"[PARAM][INFO][param.c:32]Handle set param msgId 8 pid 12 key: bootevent.appfwk.ready\n" +
                b"unrelated [14.111111] USB_STATE=CONFIGURED\n")
        stdout = io.StringIO()
        with redirect_stdout(stdout):
            diag.summarize("test", data)
        report = stdout.getvalue()
        for label in ("foundation_sigkill", "accountmgr_sigkill", "render_service_exit_zero",
                      "appspawn_exit_zero", "foundation_start", "render_service_start",
                      "appspawn_start", "accountmgr_start", "set_appfwk_ready"):
            count = 2 if label == "foundation_sigkill" else 1
            self.assertIn(f"test_{label}_count={count}\n", report)
            self.assertIn(f"test_{label}_first_ms=39918\n", report)
        for text in ("usb_configured_first_ms", "76543", "03:04", "param.c", "[Init]"):
            self.assertNotIn(text, report)

    def test_hilog_adjacent_is_a_hint_not_a_match_or_snapshot(self):
        clock = b"01-02 03:04:05.123 <6> [37.600"
        older = (b"01-02 03:04:05.122 HiLog notice\n" +
                 clock + b"011] CPU: 2 PID: 1 Comm: example 5.10.276 #14\n" +
                 clock + b"341] ordinary message\n")
        newer = (clock + b"372] USB_STATE=CONFIGURED\n" +
                 clock + b"412] unrelated message\n")
        candidate = (b"Linux version 5.10.276 (example) #14 SMP", (b"5.10.276", b"14"))
        args = ["--hdc", __file__, "--boot", "trial.img", "--hilog", "2", "--keep-local"]
        for enabled in (False, True):
            stdout = io.StringIO()
            replies = [None] * len(diag.SOURCES) + [gzip.compress(newer), gzip.compress(older)]
            with self.subTest(enabled=enabled), tempfile.TemporaryDirectory() as tmp, \
                    redirect_stdout(stdout), patch.object(tempfile, "tempdir", tmp), \
                    patch.object(diag, "boot_banner", return_value=candidate), \
                    patch.object(diag, "connected_target", return_value="device"), \
                    patch.object(diag, "hilog_sources", return_value=["new", "old"]), \
                    patch.object(diag, "read_remote", side_effect=replies):
                self.assertEqual(diag.main(args + (["--hilog-adjacent"] if enabled else [])), 0)
                directory, = Path(tmp).iterdir()
                self.assertEqual([p.name for p in directory.iterdir()], ["hilog_kmsg_001.gz"])
                report = stdout.getvalue()
                self.assertIn("hilog_matched=1\n", report)
                self.assertIn("hilog_kmsg_001_usb_configured_count=0\n", report)
                if enabled:
                    for field in ("gap_us=31", "after_rank=1", "usb_configured_count=1"):
                        self.assertIn(f"hilog_adjacent_000_{field}\n", report)
                    self.assertIn("hilog_adjacent_count=1\n", report)
                else:
                    self.assertNotIn("hilog_adjacent", report)
                for text in ("hilog_kmsg_000", "adjacent_000_candidate", "example", "03:04", "USB_STATE"):
                    self.assertNotIn(text, report)

    def test_hilog_adjacent_rejects_gaps_and_mixed_boot_evidence(self):
        line = b"01-02 03:04:05.123 <6> [37.600"
        banner = b"Linux version 5.10.276 (example) #14 SMP"
        candidate = (banner, (b"5.10.276", b"14"))
        older = line + b"011] " + banner + b"\n" + line + b"341] ordinary\n"
        newer = line + b"372] USB_STATE=CONNECTED\n" + line + b"412] ordinary\n"
        tag = f"{zlib.crc32(banner):08x}".encode()
        self.assertEqual(diag.adjacent_gap(older, newer, candidate, tag), 31)
        for bad in (newer[:-1], newer.replace(b"412]", b"001]"), newer.replace(b"372]", b"341]"),
                    newer.replace(b"37.600", b"37.601"), newer.replace(b"05.123", b"05.124"),
                    newer.replace(b"05.123 <6> [37.600412", b"05.122 <6> [37.600412"),
                    newer.replace(b"ordinary", b"Run /init as init process"),
                    newer.replace(b"ordinary", b"Starting kernel"),
                    newer.replace(b"ordinary", b"NEXTKMSG1 incomplete"),
                    newer.replace(b"ordinary", b"CPU: 1 PID: 2 Comm: example 5.10.276 #99"),
                    newer.replace(b"ordinary", banner), b"unframed\n" + newer):
            self.assertIsNone(diag.adjacent_gap(older, bad, candidate, tag))
        for mixed in (older + older, b"Log notice\n" + older,
                      older.replace(b"ordinary", b"CPU: 1 PID: 2 Comm: example 5.10.276 #99"),
                      older.replace(b"ordinary", b"ramoops: NEXTKMSG1 incomplete"),
                      older.replace(b"ordinary", b"ramoops: NEXTKMSG1 00000000 37 00000001")):
            self.assertIsNone(diag.adjacent_gap(mixed, newer, candidate, tag))
        for middle in (None, b"not gzip"):
            stdout = io.StringIO()
            with tempfile.TemporaryDirectory() as tmp, redirect_stdout(stdout), \
                    patch.object(diag, "boot_banner", return_value=candidate):
                (Path(tmp) / "hilog_kmsg_000.gz").write_bytes(gzip.compress(newer))
                if middle:
                    (Path(tmp) / "hilog_kmsg_001.gz").write_bytes(middle)
                (Path(tmp) / "hilog_kmsg_002.gz").write_bytes(gzip.compress(older))
                self.assertEqual(diag.main(["--snapshot-dir", tmp, "--boot", "trial.img",
                                            "--hilog", "3", "--hilog-adjacent"]), 0)
            self.assertIn("hilog_adjacent_count=0\n", stdout.getvalue())
            self.assertNotIn("hilog_adjacent_000", stdout.getvalue())

    def test_hilog_private_capture_and_replay(self):
        banner = b"Linux version 5.10.276 (example) #14 SMP PREEMPT sample"
        cpu = b"CPU: 2 PID: 2 Comm: example 5.10.276 #14\n"
        archive = gzip.compress(cpu + b"hi6526_probe success\nhisi_tcpc_probe +\n"
                                b"adapter typec is not ready\n"
                                b"udc-core: added [example] to list of pending drivers\n")
        replies = [None] * len(diag.SOURCES) + [
            gzip.compress(cpu.replace(b"#14", b"#13") + b"USB_STATE=CONFIGURED\n"),
            archive, b"broken", gzip.compress(banner + b"\nhandle_event CHARGER_CONNECT\n"),
            subprocess.TimeoutExpired("hdc", 2)]
        args = ["--boot", "trial.img", "--hilog", "5"]
        stdout = io.StringIO()
        with tempfile.TemporaryDirectory() as tmp, redirect_stdout(stdout), \
                patch.object(tempfile, "tempdir", tmp), \
                patch.object(diag, "boot_banner", return_value=(banner, (b"5.10.276", b"14"))):
            with patch.object(diag, "connected_target", return_value="device"), \
                    patch.object(diag, "hilog_sources", return_value=["example"] * 5), \
                    patch.object(diag, "read_remote", side_effect=replies):
                self.assertEqual(diag.main(args + ["--hdc", __file__, "--keep-local"]), 0)
            directory, = Path(tmp).iterdir()
            self.assertEqual(sorted(p.name for p in directory.iterdir()),
                             ["hilog_kmsg_001.gz", "hilog_kmsg_003.gz"])
            snapshot = directory / "hilog_kmsg_001.gz"
            self.assertEqual(snapshot.read_bytes(), archive)
            self.assertEqual(snapshot.stat().st_mode & 0o077, 0)
            with patch.object(subprocess, "run") as run:
                self.assertEqual(diag.main(args + ["--snapshot-dir", str(directory)]), 0)
                run.assert_not_called()
        output = stdout.getvalue()
        for field in ("candidate_cpu", "charger_probe_marker", "tcpc_probe_marker",
                      "typec_adapter_missing", "udc_pending"):
            self.assertEqual(output.count(f"hilog_kmsg_001_{field}_count=1\n"), 2)
        self.assertEqual(output.count("hilog_kmsg_003_usb_attach_event_count=1\n"), 2)
        self.assertEqual(output.count("hilog_matched=2\n"), 2)
        self.assertIn("hilog_skipped=1\n", output)
        self.assertIn("hilog_timeout=yes\n", output)
        for word in ("example", "CPU:", "hilog_kmsg_000", "USB_STATE"):
            self.assertNotIn(word, output)

    def test_hilog_requires_image_and_limit(self):
        with patch.object(subprocess, "run") as run:
            with self.assertRaisesRegex(SystemExit, "--hilog-adjacent requires"):
                diag.main(["--hdc", __file__, "--hilog-adjacent"])
            for args in (["--hilog", "1"], ["--boot", "trial.img", "--hilog", "0"],
                         ["--boot", "trial.img", "--hilog", "101"]):
                with self.assertRaisesRegex(SystemExit, "--hilog requires"):
                    diag.main(["--hdc", __file__] + args)
            run.assert_not_called()

    def test_partial_capture_private_files(self):
        stdout = io.StringIO()
        replies = [subprocess.TimeoutExpired("hdc", 1), b"example", None]
        with tempfile.TemporaryDirectory() as tmp, redirect_stdout(stdout), \
                patch.object(tempfile, "tempdir", tmp), \
                patch.object(diag, "connected_target", return_value="device"), \
                patch.object(diag, "read_remote", side_effect=replies):
            self.assertEqual(diag.main(["--hdc", __file__, "--keep-local"]), 0)
            directory, = Path(tmp).iterdir()
            snapshot, = directory.iterdir()
            self.assertEqual(snapshot.name, "pstore_console.snapshot")
            self.assertEqual(snapshot.read_bytes(), b"example")
            self.assertEqual(directory.stat().st_mode & 0o077, 0)
            self.assertEqual(snapshot.stat().st_mode & 0o077, 0)
        self.assertIn("pstore_dmesg=timeout", stdout.getvalue())
        self.assertNotIn("example", stdout.getvalue())


if __name__ == "__main__":
    unittest.main()
