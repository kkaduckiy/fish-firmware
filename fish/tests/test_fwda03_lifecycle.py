"""Synthetic lifecycle fault checks. Evidence applies only to the host model."""

from dataclasses import replace
from unittest import TestCase, main

from fwd03_lifecycle import Binding, BrokerProof, Delivery, Metadata, Publisher, Receiver


BASE = Metadata("TTGO_T12", (("STATE", 60), ("SENSOR", 120)), 1)
BOOT = "2" * 32


class LifecycleFaultTests(TestCase):
    def ready_report(self):
        publisher = Publisher(BOOT)
        self.assertTrue(publisher.ready("3" * 32, 99, BASE))
        output = []
        self.assertEqual(publisher.step(99, lambda value: output.append(value) or True, utc=99), "OFFERED")
        return output[0]

    def test_denial_and_ready_order(self):
        publisher = Publisher(BOOT)
        self.assertFalse(publisher.ready("3" * 32, 1, BASE, storage_ready=False))
        self.assertFalse(publisher.ready("3" * 32, 1, BASE, tls_ready=False))
        self.assertEqual(publisher.step(100, lambda _: self.fail("unexpected send")), "IDLE")
        report = self.ready_report()
        self.assertEqual((report.cause, report.sequence, report.qos, report.retained), ("READY", 1, 0, False))

    def test_storm_never_retries_previous_session(self):
        publisher = Publisher(BOOT)
        for i in range(100):
            session = f"{i+1000:032x}"
            self.assertTrue(publisher.ready(session, i, BASE))
            self.assertEqual(publisher.step(i, lambda _: False), "RETRY")
            publisher.disconnect()
            self.assertFalse(publisher.pending)
        self.assertEqual(publisher.step(500, lambda _: self.fail("pending stale frame")), "IDLE")

    def test_coalesce_and_periodic_groups_independent(self):
        publisher = Publisher(BOOT)
        publisher.ready("3" * 32, 0, BASE)
        output = []
        offer = lambda value: output.append(value) or True
        publisher.step(0, offer)
        self.assertFalse(publisher.changed(1, BASE))
        publisher.changed(2, replace(BASE, config_revision=2))
        publisher.changed(3, replace(BASE, config_revision=3))
        self.assertEqual(publisher.step(3, offer), "IDLE")
        publisher.step(4, offer)
        self.assertEqual([r.cause for r in output], ["READY", "CHANGE"])
        self.assertEqual(output[-1].metadata.config_revision, 3)
        self.assertEqual(output[-1].metadata.groups, BASE.groups)
        publisher.step(100, offer)
        self.assertEqual(len(output), 2)

    def test_transport_delivery_refusals_leave_cursor_empty(self):
        report = self.ready_report()
        for delivery, expected in (
            (Delivery(scope="F2"), "DENY"), (Delivery(revision=2), "DENY"),
            (Delivery(retained=True), "STALE"), (Delivery(queued=True), "STALE"),
            (Delivery(duplicate=True), "REPLAY"),
        ):
            with self.subTest(delivery=delivery):
                server = Receiver()
                self.assertEqual(server.observe(report, delivery, 100).outcome, expected)
                self.assertIsNone(server.current)
        self.assertEqual(Receiver(Binding(exclusive=False)).observe(report, Delivery(), 100).outcome, "QUARANTINE")
        self.assertEqual(Receiver(Binding(revoked=True)).observe(report, Delivery(), 100).outcome, "DENY")

    def test_proof_expiry_wrong_principal_and_generation_conflict(self):
        report = self.ready_report()
        binding = Binding(verified_profile=BASE.profile)
        proof = BrokerProof(binding.broker, binding.route, binding.principal, binding.revision, 1, 100, report)
        for invalid, now in ((replace(proof, principal="foreign"),100), (replace(proof, observed_at=70),100)):
            verdict = Receiver(binding).observe(report, Delivery(), now, invalid)
            self.assertEqual(verdict.outcome, "REVIEW")
            self.assertIsNone(verdict.online_until)
            self.assertFalse(verdict.auto)
        server = Receiver(binding)
        self.assertEqual(server.observe(report, Delivery(), 100, proof).online_until, 130)
        self.assertEqual(server.observe(replace(report, generation=2), Delivery(), 100).outcome, "CONFLICT")
        self.assertEqual(server.observe(replace(report, session="4"*32), Delivery(), 100).outcome, "SESSION_UNPROVEN")

    def test_time_boundaries(self):
        report = self.ready_report()
        for utc, expected in ((None,"REVIEW"), (105,"REVIEW"), (106,"STALE"), (70,"REVIEW"), (69,"STALE")):
            with self.subTest(utc=utc):
                received = Receiver().observe(replace(report, utc=utc), Delivery(), 100)
                self.assertEqual(received.outcome, expected)
                self.assertIsNone(received.online_until)
                self.assertFalse(received.auto)


if __name__ == "__main__":
    main()
