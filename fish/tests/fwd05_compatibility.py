"""FWD-05 offline compatibility assertions over the pinned G1 fixtures."""
from dataclasses import replace
from pathlib import Path
import copy
import subprocess
import unittest

from fwd02_contract import Reject, decode, serialize
from fwd03_lifecycle import Binding, BrokerProof, Delivery, Metadata, Receiver, Report
from fwda_contract import MANIFEST, RELEASE, load_inputs


class Compatibility(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with (RELEASE / "G1-manifest.json").open("rb") as manifest:
            cls.schema, cls.cases = load_inputs(manifest)
        print("G1 synthetic only", MANIFEST)

    def decode_case(self, name):
        return decode(self.cases[name]["payload"].encode(), self.schema)

    def report(self, name):
        body = self.decode_case(name)
        metadata = Metadata(body["profile"],
                            tuple((g["kind"], g["periodS"]) for g in body["groups"]),
                            body["configRev"])
        return Report(body["id"], body["gen"], body["boot"], body["session"],
                      body["seq"], body["cause"], metadata, body["utc"])

    def test_tc27_unknown_native_schema_cannot_be_silently_admitted(self):
        for name in ("N09", "N10"):
            with self.subTest(name=name), self.assertRaises(Reject):
                self.decode_case(name)
        registered = self.cases["L10"]
        self.assertEqual(registered["expected"]["decision"], "MON_ONLY")
        self.assertEqual(registered["expected"]["controllerDelta"], 0)

    def test_tc28_report_period_and_config_revision_are_metadata(self):
        original = self.decode_case("N01")
        changed = self.decode_case("N23")
        self.assertEqual(changed["cause"], "CHANGE")
        self.assertNotEqual(changed["configRev"], original["configRev"])
        self.assertTrue(changed["groups"])
        for field in ("ACK", "persisted", "readback", "requestId", "samplingSeconds", "retentionSeconds"):
            candidate = {**changed, field: True}
            with self.subTest(field=field), self.assertRaisesRegex(Reject, "SHAPE"):
                serialize(candidate, self.schema, confirmed=changed["profile"])
        self.assertEqual(decode(serialize(changed, self.schema, confirmed=changed["profile"]),
                                self.schema), changed)

    def test_tc29_reconnection_keeps_device_identity_and_expired_epoch_is_rejected(self):
        original = self.report("N01")
        binding = Binding(verified_profile=original.metadata.profile)
        receiver = Receiver(binding)
        start = 1_800_000_001

        def proof(frame, epoch, timestamp):
            return BrokerProof(binding.broker, binding.route, binding.principal,
                               binding.revision, epoch, timestamp, frame)

        first = receiver.observe(original, Delivery(), start, proof(original, 1, start))
        self.assertEqual(first.outcome, "SESSION_VERIFIED")
        self.assertFalse(first.auto)
        next_frame = replace(original, session="4" * 32, utc=start + 1)
        self.assertEqual(receiver.observe(next_frame, Delivery(), start + 1).outcome,
                         "SESSION_UNPROVEN")
        fresh = receiver.observe(next_frame, Delivery(), start + 1, proof(next_frame, 2, start + 1))
        self.assertEqual(fresh.outcome, "SESSION_VERIFIED")
        self.assertEqual(receiver.current.device_id, original.device_id)
        self.assertEqual(receiver.current.generation, original.generation)
        self.assertFalse(fresh.auto)
        self.assertEqual(receiver.observe(original, Delivery(), start + 1,
                                          proof(original, 1, start)).outcome, "REPLAY")

    def test_tc29_changed_owner_reset_or_restoration_hold_do_not_replace_cursor(self):
        original = self.report("N01")
        receiver = Receiver()
        stamp = 1_800_000_001
        self.assertEqual(receiver.observe(original, Delivery(), stamp).outcome, "REVIEW")
        cursor = copy.copy(receiver.current)
        for delivery in (Delivery(scope="F2"), Delivery(broker="B2"),
                         Delivery(route="tele/Renamed/FISH_DISCOVERY"), Delivery(revision=2)):
            with self.subTest(delivery=delivery):
                self.assertEqual(receiver.observe(original, delivery, stamp).outcome, "DENY")
                self.assertEqual(receiver.current, cursor)
        for incoming in (self.report("N08"), replace(original, device_id="4" * 32)):
            self.assertEqual(receiver.observe(incoming, Delivery(), stamp).outcome, "CONFLICT")
            self.assertEqual(receiver.current, cursor)
        self.assertEqual(Receiver(Binding(hold=True)).observe(original, Delivery(), stamp).outcome,
                         "DENY")

    def test_tc31_manifest_has_no_registration_or_physical_side_effect_oracle(self):
        self.assertEqual(len(self.cases), 59)
        for case in self.cases.values():
            with self.subTest(case=case["case"]):
                expected = case["expected"]
                self.assertEqual(case["source"], "synthetic")
                for counter in ("controllerDelta", "commandCount", "bindingDelta", "feederDelta"):
                    self.assertEqual(expected[counter], 0)
                self.assertIs(expected["physicalActuation"], False)
                self.assertIs(expected["auto"], False)


if __name__ == "__main__":
    root = Path(__file__).resolve().parents[2]
    print("firmware_head", subprocess.check_output(["git", "rev-parse", "HEAD"],
                                                     cwd=root, text=True).strip(), flush=True)
    unittest.main()
