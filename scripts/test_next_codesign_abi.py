#!/usr/bin/env python3
"""Offline ARM64 declaration checks. No device, image or signing material."""

from contextlib import redirect_stdout
import io
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

import next_codesign_abi as abi


XPM = """
#define MAX_OWNERID_LEN 64
struct xpm_config {
    uint64_t region_addr;
    uint64_t region_length;
    uint32_t id_type;
    char ownerid[MAX_OWNERID_LEN];
};
#define XPM_SET_REGION _IOW('x', 1, struct xpm_config)
#define XPM_SET_OWNERID _IOW('x', 2, struct xpm_config)
"""


@unittest.skipUnless(shutil.which("clang"), "ARM64 declaration checks require clang")
class LayoutTests(unittest.TestCase):
    def test_valid_baseline(self):
        header = abi.ROOT / "include/uapi/linux/fsverity.h"
        self.assertEqual(abi.check_layout("fsverity_enable_arg", header.read_text()), "matches")
        self.assertEqual(abi.check_layout("xpm_config", XPM), "matches")

    def test_same_size_changes(self):
        for record in (
            XPM.replace("64\n", "63\n"),
            XPM.replace("};", "uint32_t extra; };"),
            XPM.replace("region_addr", "temp").replace("region_length", "region_addr").replace(
                "temp", "region_length"),
            XPM.replace("'x', 2", "'x', 3"),
            XPM.replace("_IOW", "_IOR"),
        ):
            with self.subTest(declaration=record):
                self.assertEqual(abi.check_layout("xpm_config", record), "mismatch")

    def test_missing_ambiguous_and_malformed(self):
        self.assertEqual(abi.check_layout("xpm_config", "/*" + XPM + "*/"), "missing")
        self.assertEqual(abi.check_layout("xpm_config", XPM + XPM), "ambiguous")
        self.assertEqual(abi.check_layout("xpm_config", XPM + "#define MAX_OWNERID_LEN 64\n"), "ambiguous")
        self.assertEqual(abi.check_layout("xpm_config", XPM.replace("XPM_SET_REGION", "other")), "missing")
        self.assertEqual(abi.check_layout("xpm_config", XPM.replace("char ", "badtype ")), "compile-error")

    def test_split_sources_and_incomplete_tree(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            paths = abi.sources(root, root / "common")
            header, source = paths["xpm_config"]
            self.assertEqual(header.parent, root / "common/xpm/core")
            self.assertEqual(abi.sources(root, None)["cert_chain_info"][0].parent, root / "fs/code_sign")
            header.parent.mkdir(parents=True)
            a, b = XPM.split("};")
            header.write_text(a + "};")
            source.write_text(b)
            report = io.StringIO()
            argv = ["audit", "--kernel", tmp, "--common-modules", str(root / "common")]
            with patch.object(sys, "argv", argv), redirect_stdout(report):
                self.assertEqual(abi.main(), 2)
            self.assertIn("xpm_config=matches\n", report.getvalue())
            self.assertEqual(report.getvalue().count("=missing\n"), 6)
            self.assertNotIn(tmp, report.getvalue())


if __name__ == "__main__":
    unittest.main()
