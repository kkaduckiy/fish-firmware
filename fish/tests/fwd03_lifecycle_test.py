"""FWD-03 synthetic publisher and review fixtures for FWD-TC-15…20."""
from dataclasses import replace
import unittest

from fwd03_lifecycle import (
    Binding, BrokerProof, Delivery, MAX_SEQUENCE, Metadata, Publisher, Receiver,
)

BOOT = "2" * 32
SESSION_A = "3" * 32
SESSION_B = "4" * 32
TTGO = Metadata("TTGO_T12", (("STATE", 60), ("SENSOR", 60)), 1)
CHANGED = replace(TTGO, config_revision=2)


class LifecycleTest(unittest.TestCase):
    def setUp(self):
        self.publisher = Publisher(BOOT)
        self.frames = []

    def accept(self, frame):
        self.frames.append(frame)
        return True

    def opening(self, session=SESSION_A, *, utc=100):
        self.assertTrue(self.publisher.ready(session, 0, TTGO))
        self.assertEqual(self.publisher.step(0, self.accept, utc=utc), "OFFERED")
        return self.frames[-1]

    def proof(self, frame, epoch=1, now=100):
        return BrokerProof("B1", Delivery().route, "pub-N", 1, epoch, now, frame)

    def test_tc15_suppression_until_ready_and_effective_coalescing(self):
        self.assertFalse(self.publisher.ready(SESSION_A, 0, TTGO, tls_ready=False))
        self.assertFalse(self.publisher.ready(SESSION_A, 0, TTGO, storage_ready=False))
        self.assertEqual(self.publisher.step(1, self.accept), "IDLE")
        opening = self.opening()
        self.assertFalse(self.publisher.ready(SESSION_A, 1, TTGO))
        self.assertFalse(self.publisher.changed(1, TTGO))
        self.assertTrue(self.publisher.changed(2, CHANGED))
        latest = replace(CHANGED, config_revision=3)
        self.assertTrue(self.publisher.changed(3, latest))
        self.assertEqual(self.publisher.step(3, self.accept), "IDLE")
        self.assertEqual(self.publisher.step(4, self.accept), "OFFERED")
        self.assertEqual((self.frames[-1].cause, self.frames[-1].metadata), ("CHANGE", latest))
        self.assertEqual([frame.sequence for frame in self.frames], [1, 2])
        self.assertTrue(all((frame.qos, frame.retained) == (0, False) for frame in self.frames))
        self.assertEqual(opening.metadata.groups, self.frames[-1].metadata.groups)

    def test_tc15_change_spacing_and_reversion(self):
        self.opening()
        self.publisher.changed(1, CHANGED)
        self.assertEqual(self.publisher.step(3, self.accept), "OFFERED")
        self.publisher.changed(4, TTGO)
        self.publisher.changed(5, CHANGED)
        self.assertFalse(self.publisher.pending)
        self.publisher.changed(6, TTGO)
        self.assertEqual(self.publisher.step(12, self.accept), "IDLE")
        self.assertEqual(self.publisher.step(13, self.accept), "OFFERED")

    def test_tc16_one_retry_and_fresh_reconnect(self):
        attempts = []
        def reject(frame):
            attempts.append(frame)
            return False

        self.publisher.ready(SESSION_A, 0, TTGO)
        self.assertEqual(self.publisher.step(0, reject), "RETRY")
        self.assertEqual(self.publisher.step(1, reject), "IDLE")
        self.assertEqual(self.publisher.step(2, reject), "DROPPED")
        self.assertEqual(self.publisher.step(99, reject), "IDLE")
        self.assertEqual(len(attempts), 2)
        self.publisher.disconnect()
        self.assertFalse(self.publisher.changed(100, CHANGED))
        self.assertTrue(self.publisher.ready(SESSION_B, 101, CHANGED))
        self.assertEqual(self.publisher.step(101, self.accept), "OFFERED")
        frame = self.frames[0]
        self.assertEqual((frame.session, frame.sequence, frame.metadata), (SESSION_B, 1, CHANGED))

    def test_tc16_cancels_pending_across_reconnect_storm(self):
        for i in range(500):
            session = f"{500 + i:032x}"
            self.assertTrue(self.publisher.ready(session, i, TTGO))
            self.assertTrue(self.publisher.pending)
            self.publisher.disconnect()
            self.assertFalse(self.publisher.pending)
            self.assertEqual(self.publisher.step(i, self.accept), "IDLE")
        self.assertEqual(len(self.frames), 0)

    def test_tc17_heartbeat_disabled(self):
        opening = self.opening()
        for now in range(1, 601):
            self.assertEqual(self.publisher.step(now, self.accept), "IDLE")
        self.assertEqual(self.frames, [opening])
        self.assertEqual(opening.metadata.groups, TTGO.groups)

    def test_tc18_session_transition_requires_external_epoch(self):
        old = self.opening()
        fresh = replace(old, session=SESSION_B, boot="5" * 32, utc=101)
        rx = Receiver(Binding(verified_profile=TTGO.profile))
        self.assertEqual(rx.observe(old, Delivery(), 100, self.proof(old)).outcome, "SESSION_VERIFIED")
        self.assertEqual(rx.observe(fresh, Delivery(), 101).outcome, "SESSION_UNPROVEN")
        self.assertEqual(rx.observe(fresh, Delivery(), 101, self.proof(fresh, 1)).outcome, "REPLAY")
        new_proof = self.proof(fresh, 2, 101)
        self.assertEqual(rx.observe(fresh, Delivery(), 101, new_proof).online_until, 131)
        self.assertEqual(rx.observe(old, Delivery(), 101, self.proof(old)).outcome, "REPLAY")
        self.assertEqual(rx.observe(old, Delivery(), 101).outcome, "REPLAY")
        self.assertEqual(rx.current, fresh)

    def test_tc18_replay_and_gap(self):
        opening = self.opening()
        rx = Receiver()
        change = replace(opening, sequence=3, cause="CHANGE")
        self.assertEqual(rx.observe(change, Delivery(), 100).outcome, "SESSION_UNPROVEN")
        self.assertEqual(rx.observe(opening, Delivery(), 100).outcome, "REVIEW")
        self.assertEqual(rx.observe(change, Delivery(), 100).outcome, "REVIEW")
        self.assertEqual(rx.gaps, 1)
        self.assertEqual(rx.observe(change, Delivery(), 100).outcome, "REPLAY")

    def test_tc18_sequence_exhaustion_waits_for_next_session(self):
        self.opening()
        self.publisher._next_sequence = MAX_SEQUENCE
        self.publisher.changed(2, CHANGED)
        self.assertEqual(self.publisher.step(4, self.accept), "OFFERED")
        self.assertEqual(self.frames[-1].sequence, MAX_SEQUENCE)
        self.publisher.changed(14, TTGO)
        self.assertEqual(self.publisher.step(16, self.accept), "IDLE")
        self.assertEqual(self.opening(SESSION_B).sequence, 1)

    def test_tc19_hold_retain_queue_duplicate_and_invalid_time(self):
        report = self.opening()
        for delivery, expected in (
            (replace(Delivery(), retained=True), "STALE"),
            (replace(Delivery(), live=False), "STALE"),
            (replace(Delivery(), queued=True), "STALE"),
            (replace(Delivery(), duplicate=True), "REPLAY"),
        ):
            self.assertEqual(Receiver().observe(report, delivery, 100).outcome, expected)
        self.assertEqual(Receiver().observe(report, Delivery(), 131).outcome, "STALE")
        self.assertEqual(Receiver().observe(replace(report, utc=106), Delivery(), 100).outcome, "STALE")
        unknown = replace(report, utc=None)
        result = Receiver(Binding(verified_profile=TTGO.profile)).observe(
            unknown, Delivery(), 100, self.proof(unknown)
        )
        self.assertEqual((result.outcome, result.online_until, result.auto), ("REVIEW", None, False))
        self.assertEqual(Receiver(Binding(hold=True)).observe(report, Delivery(), 100).outcome, "DENY")

    def test_tc20_scope_proof_and_clone(self):
        frame = self.opening()
        delivery = Delivery()
        self.assertEqual(Receiver(Binding(exclusive=False)).observe(frame, delivery, 100).outcome, "QUARANTINE")
        for field, value in (("broker", "B2"), ("route", delivery.route.lower()),
                             ("scope", "F2"), ("revision", 2)):
            altered = replace(delivery, **{field: value})
            self.assertEqual(Receiver().observe(frame, altered, 100).outcome, "DENY")
        self.assertEqual(Receiver(Binding(revoked=True)).observe(frame, delivery, 100).outcome, "DENY")
        for invalid_proof in (replace(self.proof(frame), principal="outsider"),
                              replace(self.proof(frame), observed_at=70),
                              replace(self.proof(frame), revision=2)):
            result = Receiver(Binding(verified_profile=TTGO.profile)).observe(frame, delivery, 100, invalid_proof)
            self.assertEqual((result.outcome, result.online_until, result.auto), ("REVIEW", None, False))
        rx = Receiver()
        rx.observe(frame, delivery, 100)
        self.assertEqual(rx.observe(replace(frame, generation=2), delivery, 100).outcome, "CONFLICT")


if __name__ == "__main__":
    unittest.main()
