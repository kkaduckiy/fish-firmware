"""Negative controls for the isolated FWDA runner. No device/network use."""
import contextlib
import fcntl
import io
import json
import subprocess
import sys
import unittest
from unittest.mock import patch

import fwda_contract as fw


class RunnerTests(unittest.TestCase):
    def invoke(self, args, code, result):
        p = subprocess.run([sys.executable, "-B", fw.__file__, *args],
                           capture_output=True, text=True, timeout=25)
        self.assertEqual(p.returncode, code)
        self.assertEqual(p.stderr, "")
        self.assertNotIn("SYNTHETIC_", p.stdout)
        r = json.loads(p.stdout)
        self.assertEqual(r["result"], result)
        self.assertEqual(r["hardware"], "BLOCKED")
        return r

    def test_no_implicit_scope(self):
        self.invoke([], 2, "DENY_SCOPE_OR_TARGET")

    def test_unapproved_inputs_never_echoed(self):
        for args in [["--scope", "hil", "--namespace", "B1/F1", "--dry-run"],
                     ["--scope", "synthetic", "--namespace", "B1/F2"],
                     fw.OPTIONS + ["--broker", "SYNTHETIC_TARGET"],
                     fw.OPTIONS + ["--upload"], fw.OPTIONS + ["--scope", "hil"]]:
            with self.subTest(args=args):
                self.invoke(args, 2, "DENY_SCOPE_OR_TARGET")

    def test_lock_and_dry_run(self):
        with (fw.RELEASE / "G1-manifest.json").open("rb") as locked:
            fcntl.flock(locked, fcntl.LOCK_EX | fcntl.LOCK_NB)
            self.invoke(fw.OPTIONS, 2, "BUSY")
        r = self.invoke(fw.OPTIONS + ["--dry-run"], 0, "PREFLIGHT_ONLY")
        self.assertEqual(set(r["rows"].values()), {"NOT_RUN"})

    def test_manifest_damage(self):
        with self.assertRaisesRegex(fw.Gate, "MANIFEST_HASH"):
            fw.load_inputs(io.BytesIO(b"{}"))

    def test_failure_and_interruption(self):
        for error, code, reason in [(fw.Gate("CONTROL"), 1, "CONTROL"),
                                    (InterruptedError(), 130, "INTERRUPTED"),
                                    (ValueError("SYNTHETIC_SECRET"), 1, "ABORT_ValueError")]:
            out = io.StringIO()
            with patch.object(fw, "golden", side_effect=error), contextlib.redirect_stdout(out):
                self.assertEqual(fw.main(fw.OPTIONS), code)
            self.assertNotIn("SYNTHETIC_SECRET", out.getvalue())
            r = json.loads(out.getvalue())
            self.assertEqual(r["result"], reason)
            self.assertEqual(r["rows"]["FWDA-EX-09-L0"], "FAIL")
            self.assertEqual(r["rows"]["FWDA-EX-10-L0"], "NOT_RUN")

    def test_only_l0_can_pass(self):
        r = self.invoke(fw.OPTIONS, 0, "PASS_L0_ONLY")
        self.assertEqual(len(r["rows"]), 11)
        for key, verdict in r["rows"].items():
            self.assertTrue(verdict.startswith("PASS" if key.endswith("L0") else "BLOCKED"))


if __name__ == "__main__":
    unittest.main()
