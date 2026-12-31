"""FWD-01. Synthetic host specification, never linked to Tasmota or a live broker.

Run: python3 -B fish/tests/fwd01_identity.py -v
Single writer. The fixture assumes an atomic selector and an independent prior
provisioning record. Neither primitive has been proven on the target.
"""
import copy
from dataclasses import dataclass, field
import re
import struct
import unittest
import zlib


# Internal fixture encoding only, not a device storage allocation or MQTT field.
BODY = struct.Struct(">B16sII")
CRC = struct.Struct(">I")
SIZE = BODY.size + CRC.size
MAX_U32 = (1 << 32) - 1


@dataclass(frozen=True)
class Claim:
    device: str
    generation: int
    revision: int

    def validate(self):
        if not isinstance(self.device, str) or not re.fullmatch("[0-9a-f]{32}", self.device):
            raise ValueError("invalid ID")
        if self.device == "0" * 32:
            raise ValueError("reserved ID")
        for number in (self.generation, self.revision):
            if type(number) is not int or not 1 <= number <= MAX_U32:
                raise ValueError("invalid counter")

    def encode(self, version=1):
        self.validate()
        body = BODY.pack(version, bytes.fromhex(self.device), self.generation, self.revision)
        return body + CRC.pack(zlib.crc32(body))

    @classmethod
    def decode(cls, raw):
        if len(raw) != SIZE:
            raise ValueError("torn record")
        body = raw[:BODY.size]
        if CRC.unpack_from(raw, BODY.size)[0] != zlib.crc32(body):
            raise ValueError("invalid checksum")
        version, device, generation, revision = BODY.unpack(body)
        if version != 1:
            raise ValueError("unsupported schema")
        claim = cls(device.hex(), generation, revision)
        claim.validate()
        return claim


@dataclass
class Model:
    slots: list = field(default_factory=lambda: [b"", b""])
    selected: int | None = None
    writes: int = 0
    # Sentinel for opaque non-identity records, not a physical layout.
    adjacent: bytes = b"plan:42|cal:350|safety:locked|configRev:18"

    def read(self):
        if self.selected is None and self.slots == [b"", b""]:
            return "EMPTY", None
        if type(self.selected) is not int or self.selected not in (0, 1):
            return "REVIEW", None
        try:
            return "VALID", Claim.decode(self.slots[self.selected])
        except ValueError:
            # Never silently fall back to a previously revoked generation.
            return "REVIEW", None

    def observe(self, *, reset=False, source_conflict=False, prior=None):
        state, claim = self.read()
        if state != "VALID":
            return "SUPPRESS_NO_PUBLISH", None
        if reset or source_conflict or prior != claim:
            return "REVIEW", None
        # Identity can be reported, not authenticated or trusted automatically.
        return "CLAIM_ONLY", claim

    def provision(self, proposed, *, authorization, cut=SIZE,
                  bad_readback=False, stop_before_select=False, lost_ack=False):
        """Authorization is independent evidence supplied by a test, not a wire flag."""
        proposed.validate()
        state, current = self.read()
        if state == "VALID" and current == proposed:
            return "NO_OP"
        if state == "EMPTY":
            if authorization != "VERIFIED_UNUSED" or (proposed.generation, proposed.revision) != (1, 1):
                return "DENIED"
            target = 0
        elif state == "VALID":
            if authorization != "REVOKED_AND_REVIEWED" or proposed.device != current.device:
                return "DENIED"
            if (proposed.generation != current.generation + 1
                    or proposed.revision != current.revision + 1):
                return "DENIED"
            target = 1 - self.selected
        else:
            return "DENIED"
        if not 0 <= cut <= SIZE:
            raise ValueError("fault position")
        raw = proposed.encode()
        self.slots[target] = raw[:cut]
        self.writes += 1
        if bad_readback or self.slots[target] != raw or stop_before_select:
            return "UNCONFIRMED"
        # Only this simulated atomic point changes the active generation.
        self.selected = target
        self.writes += 1
        if lost_ack or self.read() != ("VALID", proposed):
            return "UNCONFIRMED"
        return "MODEL_COMMITTED"


A = Claim("1" * 32, 1, 1)
B = Claim(A.device, 2, 2)
NEW = "VERIFIED_UNUSED"
RESET = "REVOKED_AND_REVIEWED"


class IdentityTests(unittest.TestCase):
    def initial(self):
        m = Model()
        self.assertEqual(m.provision(A, authorization=NEW), "MODEL_COMMITTED")
        return m

    def test_tc03_reload_stable(self):
        m = self.initial()
        for _ in range(100):
            m = copy.deepcopy(m)
            self.assertEqual(m.observe(prior=A), ("CLAIM_ONLY", A))
        self.assertEqual(m.writes, 2)

    def test_tc04_explicit_init_only(self):
        m = Model()
        for status in (None, "LEGACY_UNKNOWN", "WIPED", "REVIEW"):
            self.assertEqual(m.provision(A, authorization=status), "DENIED")
        self.assertEqual(m.provision(B, authorization=NEW), "DENIED")
        self.assertEqual(m.writes, 0)
        self.assertEqual(m.observe()[0], "SUPPRESS_NO_PUBLISH")
        self.assertEqual(m.provision(A, authorization=NEW), "MODEL_COMMITTED")
        self.assertEqual(m.provision(A, authorization=NEW), "NO_OP")
        self.assertEqual(m.writes, 2)

    def test_tc04_invalid_claims(self):
        m = Model()
        for ident in ("", "0" * 32, "A" * 32, "1" * 31, "f" * 33, "192.0.2.1"):
            with self.assertRaises(ValueError):
                m.provision(Claim(ident, 1, 1), authorization=NEW)
        for invalid in (0, -1, 1.5, True, MAX_U32 + 1):
            with self.assertRaises(ValueError):
                m.provision(Claim(A.device, invalid, 1), authorization=NEW)
        self.assertEqual(m.writes, 0)

    def test_tc05_reset_clone_replace(self):
        m = self.initial()
        for context in (dict(reset=True, prior=A), dict(source_conflict=True, prior=A),
                        dict(prior=None), dict(prior=B)):
            self.assertEqual(m.observe(**context), ("REVIEW", None))
        for other in (Claim("5" * 32, 2, 2), Claim(A.device, 3, 2), Claim(A.device, 2, 1)):
            self.assertEqual(m.provision(other, authorization=RESET), "DENIED")
        self.assertEqual(m.provision(B, authorization=NEW), "DENIED")
        self.assertEqual(m.provision(B, authorization=RESET), "MODEL_COMMITTED")
        self.assertEqual(m.observe(prior=A), ("REVIEW", None))
        self.assertEqual(m.read(), ("VALID", B))
        self.assertEqual(m.provision(A, authorization=RESET), "DENIED")

    def test_tc06_no_writes(self):
        m = self.initial()
        before = copy.deepcopy(m)
        for _ in range(10000):
            self.assertEqual(m.observe(prior=A), ("CLAIM_ONLY", A))
            self.assertEqual(m.provision(A, authorization=NEW), "NO_OP")
        self.assertEqual(m, before)

    def test_tc07_all_cut_points(self):
        for old, proposed, auth in ((None, A, NEW), (A, B, RESET)):
            for fault in ([dict(cut=i) for i in range(SIZE)]
                          + [dict(stop_before_select=True), dict(bad_readback=True)]):
                with self.subTest(old=old, fault=fault):
                    m = self.initial() if old else Model()
                    other = m.adjacent
                    self.assertEqual(m.provision(proposed, authorization=auth, **fault), "UNCONFIRMED")
                    boot = copy.deepcopy(m)
                    self.assertEqual(boot.read()[1], old)
                    self.assertEqual(boot.adjacent, other)
                    self.assertNotEqual(boot.observe(prior=proposed)[0], "CLAIM_ONLY")

    def test_tc07_corruption_never_rolls_back_revoked_identity(self):
        m = self.initial()
        self.assertEqual(m.provision(B, authorization=RESET), "MODEL_COMMITTED")
        for bit in range(SIZE * 8):
            broken = copy.deepcopy(m)
            raw = bytearray(broken.slots[1])
            raw[bit // 8] ^= 1 << (bit % 8)
            broken.slots[1] = bytes(raw)
            self.assertEqual(broken.read(), ("REVIEW", None))
            self.assertEqual(broken.observe(prior=A), ("SUPPRESS_NO_PUBLISH", None))
            self.assertEqual(broken.provision(A, authorization=NEW), "DENIED")

    def test_tc07_lost_ack(self):
        m = self.initial()
        self.assertEqual(m.provision(B, authorization=RESET, lost_ack=True), "UNCONFIRMED")
        self.assertEqual(m.read(), ("VALID", B))
        self.assertEqual(m.observe(prior=A), ("REVIEW", None))
        self.assertEqual(m.provision(B, authorization=RESET), "NO_OP")
        self.assertEqual(m.writes, 4)

    def test_tc08_unknown_schema_and_missing_selector(self):
        for selector, raw in [(0, A.encode(2)), (None, A.encode()), (9, A.encode()), (0, b"")]:
            m = Model(slots=[raw, b""], selected=selector)
            old = copy.deepcopy(m)
            self.assertEqual(m.read(), ("REVIEW", None))
            self.assertEqual(m.provision(A, authorization=NEW), "DENIED")
            self.assertEqual(m, old)

    def test_tc08_compatible_reload(self):
        m = self.initial()
        self.assertEqual(m.provision(B, authorization=RESET), "MODEL_COMMITTED")
        before = copy.deepcopy(m)
        for _ in range(2):
            m = copy.deepcopy(m)
            self.assertEqual(m.read(), ("VALID", B))
        self.assertEqual(m, before)
        self.assertEqual(m.adjacent, Model().adjacent)


if __name__ == "__main__":
    unittest.main()
