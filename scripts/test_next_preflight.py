#!/usr/bin/env python3
"""Offline ARM64 linked table checks using miniature kernel images."""

import struct
import tempfile
import unittest
from pathlib import Path

import next_preflight as preflight


class HmdfsMountTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.path = Path(directory.name) / "System.map"
        self.path.write_text("1000 T _text\n1040 d hmdfs_tokens\n")
        self.raw = bytearray(512)
        for token, name in enumerate((b"local_dst=%s", b"cache_dir=%s", b"user_id=%s",
                                      b"cloud_dir=%s", b"merge", b"userid=%s",
                                      b"ra_pages=%s", b"cloud_disk")):
            start = 256 + 32 * token
            self.raw[start:start + len(name)] = name
            struct.pack_into("<i4xQ", self.raw, 64 + token * 16, token, 4096 + start)

    def test_require_referenced_options_not_embedded_strings(self):
        self.assertIsNone(preflight.hmdfs_mount_error(self.raw, self.path))
        # The Android spelling is not interchangeable with the OHOS option.
        struct.pack_into("<Q", self.raw, 64 + 2 * 16 + 8, 4096 + 256 + 5 * 32)
        problem = preflight.hmdfs_mount_error(self.raw, self.path)
        self.assertIn("user_id=%s", problem)
        self.assertNotIn("cloud_dir", problem)
        self.raw[64 + 3 * 16:64 + 4 * 16] = bytes(16)
        self.assertIn("cloud_dir=%s", preflight.hmdfs_mount_error(self.raw, self.path))

    def test_require_readahead_and_separate_cloud_disk_option(self):
        for token, name in ((6, "ra_pages=%s"), (7, "cloud_disk")):
            with self.subTest(option=name):
                raw = self.raw.copy()
                struct.pack_into("<Q", raw, 64 + token * 16 + 8, 4096 + 256 + 3 * 32)
                self.assertIn(name, preflight.hmdfs_mount_error(raw, self.path))

    def test_reject_unreadable_table_and_invalid_pointers(self):
        for pointer in (4095, 4096 + len(self.raw), 4096 + len(self.raw) - 1):
            with self.subTest(pointer=pointer):
                struct.pack_into("<Q", self.raw, 72, pointer)
                self.assertIn("invalid", preflight.hmdfs_mount_error(self.raw, self.path))
        self.path.write_text("1000 T _text\n11f8 d hmdfs_tokens\n")
        self.assertIn("layout", preflight.hmdfs_mount_error(self.raw, self.path))
        self.path.write_text("1000 T _text\n1040 d hmdfs_tokens\n1040 d hmdfs_tokens\n")
        self.assertIn("ambiguous", preflight.hmdfs_mount_error(self.raw, self.path))
        self.path.unlink()
        self.assertIn("unreadable", preflight.hmdfs_mount_error(self.raw, self.path))


class TypeCInitTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.path = Path(directory.name) / "System.map"
        self.raw = bytearray(128)
        self.symbols = {"_text": 256, "__initcall_start": 320, "__initcall_end": 336,
                        "__bss_start": 384, "__bss_stop": 448, "boot_adapter_ops": 400}
        self.entries = []
        for index, (name, level) in enumerate(preflight.TYPEC_INITCALLS):
            entry = "__initcall__kmod_test__1_2_" + name + level
            self.entries.append(entry)
            slot = 320 + 4 * index
            self.symbols[entry] = slot
            self.symbols[name] = 272 + 8 * index
            struct.pack_into("<i", self.raw, slot - 256, self.symbols[name] - slot)

    def check(self, extra=""):
        self.path.write_text("".join(f"{addr:016x} d {name}\n" for name, addr in self.symbols.items()) + extra)
        return preflight.typec_init_error(self.raw, self.path)

    def test_order_and_signed_offsets(self):
        self.assertIsNone(self.check())
        self.raw[68] ^= 1
        self.assertIn("differs", self.check())

    def test_adapter_not_saved_for_later_probe(self):
        del self.symbols["boot_adapter_ops"]
        self.assertIn("storage", self.check())
        self.symbols["boot_adapter_ops"] = self.symbols["__bss_stop"]
        self.assertIn("storage", self.check())
        self.symbols["boot_adapter_ops"] -= 1
        self.assertIn("storage", self.check())

    def test_missing_duplicate_or_out_of_bounds(self):
        self.assertIn("unreadable", preflight.typec_init_error(self.raw, self.path))
        self.assertIn("ambiguous", self.check("0140 d " + self.entries[0] + "\n"))
        self.symbols["__initcall_end"] -= 1
        self.assertIn("layout", self.check())
        self.symbols["__initcall_end"] += 1
        self.symbols[self.entries[1]] = 320
        self.assertIn("layout", self.check())
        self.symbols[self.entries[1]] = 324
        self.raw = self.raw[:70]
        self.assertIn("layout", self.check())
        del self.symbols[self.entries[0]]
        self.assertIn("incomplete", self.check())


if __name__ == "__main__":
    unittest.main()
