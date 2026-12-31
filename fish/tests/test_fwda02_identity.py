"""Stage 02 fault tests for the G1 A host model, with no target access."""

from copy import deepcopy
from unittest import TestCase, main

from fwd01_identity import A, B, NEW, RESET, SIZE, Model


class IdentityFaultTests(TestCase):
    def setUp(self):
        self.model = Model()
        self.assertEqual(self.model.provision(A, authorization=NEW), "MODEL_COMMITTED")

    def test_denial_changes_no_state(self):
        snapshot = deepcopy(self.model)
        self.assertEqual(self.model.provision(B, authorization=NEW), "DENIED")
        self.assertEqual(self.model, snapshot)
        self.assertEqual(self.model.observe(prior=A, source_conflict=True), ("REVIEW", None))

    def test_retry_after_commit_ack_loss_is_read_only(self):
        other_state = self.model.adjacent
        self.assertEqual(self.model.provision(B, authorization=RESET, lost_ack=True), "UNCONFIRMED")
        self.assertEqual(self.model.observe(prior=A), ("REVIEW", None))
        committed = deepcopy(self.model)
        self.assertEqual(self.model.provision(B, authorization=RESET), "NO_OP")
        self.assertEqual(self.model, committed)
        self.assertEqual(self.model.adjacent, other_state)

    def test_power_loss_and_verified_retry(self):
        for cut in range(SIZE + 1):
            with self.subTest(cut=cut):
                model = deepcopy(self.model)
                self.assertEqual(model.provision(B, authorization=RESET, cut=cut,
                                                 stop_before_select=True), "UNCONFIRMED")
                self.assertEqual(model.read(), ("VALID", A))
                self.assertEqual(model.provision(B, authorization=RESET), "MODEL_COMMITTED")
                self.assertEqual(model.read(), ("VALID", B))
                self.assertEqual(model.adjacent, self.model.adjacent)

    def test_corrupt_selected_never_uses_old_generation(self):
        for record in (b"", B.encode(version=2), B.encode()[:-1], bytes(SIZE)):
            with self.subTest(length=len(record)):
                model = deepcopy(self.model)
                self.assertEqual(model.provision(B, authorization=RESET), "MODEL_COMMITTED")
                model.slots[model.selected] = record
                snapshot = deepcopy(model)
                self.assertEqual(model.observe(prior=B), ("SUPPRESS_NO_PUBLISH", None))
                self.assertEqual(model.provision(B, authorization=RESET), "DENIED")
                self.assertEqual(model, snapshot)


if __name__ == "__main__":
    main()
