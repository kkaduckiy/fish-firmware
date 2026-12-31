"""G1 A host-only candidate. Synthetic inputs only; no network or device code."""
import unittest
from fwda_contract import RELEASE, MANIFEST, load_inputs, parse, wire

LIMIT = 896
FIELDS = ("v protocol id gen boot session seq time utc cause fw build tasmota "
          "profile board soc channels sensors display features groups configRev").split()
ROLES = {"TTGO_T12": ("ACTUATOR", "DISPLAY"),
         "SONOFF_4CH": ("ACTUATOR",) * 4}


class Reject(ValueError):
    """Reason codes only."""


def validate(value, schema):
    if not schema.is_valid(value):
        raise Reject("SHAPE")
    if any(value[k] == "0" * 32 for k in ("id", "boot", "session")):
        raise Reject("IDENTITY")
    if value["boot"] == value["session"]:
        raise Reject("SESSION")
    groups = value["groups"] or []
    if len({g["kind"] for g in groups}) != len(groups):
        raise Reject("GROUP")
    profile = value["profile"]
    channels = value["channels"]
    if profile == "UNKNOWN":
        if channels is not None:
            raise Reject("UNVERIFIED")
    else:
        expected = [dict(id=i, role=r) for i, r in enumerate(ROLES[profile], 1)]
        if channels != expected:
            raise Reject("CONFLICT")
        if profile == "TTGO_T12" and value["display"] != "OLED":
            raise Reject("CONFLICT")


def serialize(snapshot, schema, *, confirmed=None, space=LIMIT):
    """Return one complete fixture or reject. No truncation or inferred role."""
    validate(snapshot, schema)
    if snapshot["profile"] != "UNKNOWN" and confirmed != snapshot["profile"]:
        raise Reject("UNVERIFIED")
    data = wire({key: snapshot[key] for key in FIELDS})
    if len(data) > min(space, LIMIT):
        raise Reject("OVERSIZE")
    return data


def decode(data, schema):
    if len(data) > LIMIT:
        raise Reject("OVERSIZE")
    try:
        value = parse(data)
    except (ValueError, RecursionError):
        raise Reject("JSON") from None
    validate(value, schema)
    return value


def review(old, observed):
    if any(old[k] != observed[k] for k in ("id", "gen")):
        return "IDENTITY_REVIEW"
    if any(old[k] != observed[k] for k in (
            "profile", "board", "soc", "channels", "sensors", "display",
            "features", "groups", "fw", "build", "tasmota", "configRev")):
        return "CAPABILITY_REVIEW"
    return "UNCHANGED"


def synthetic(profile):
    # Construct independently of golden payloads.
    channels = None if profile == "UNKNOWN" else [
        dict(id=i, role=r) for i, r in enumerate(ROLES[profile], 1)]
    ttgo = profile == "TTGO_T12"
    known = profile != "UNKNOWN"
    return dict(v=1, protocol="fish.discovery/1", id="1"*32, gen=1,
                boot="2"*32, session="3"*32, seq=1, time="SYNCED",
                utc=1800000000, cause="READY", fw="fixture-1",
                build="synthetic-01", tasmota=None, profile=profile,
                board=None, soc=None, channels=channels,
                sensors=[dict(type="HX711", quality="UNCALIBRATED")] if ttgo else None,
                display="OLED" if ttgo else ("NONE" if known else "UNKNOWN"),
                features=["WEIGHT", "DISPLAY"] if ttgo else None,
                groups=[dict(kind=k, periodS=60) for k in ("STATE", "SENSOR")] if known else None,
                configRev=7 if known else None)


class Host(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with (RELEASE / "G1-manifest.json").open("rb") as f:
            cls.schema, cls.cases = load_inputs(f)
        print("SYNTHETIC ONLY", MANIFEST)

    def packet(self, key):
        return self.cases[key]["payload"].encode()

    def test_tc09_independent_golden(self):
        for key, name in [("N01", "TTGO_T12"), ("N02", "SONOFF_4CH"), ("N03", "UNKNOWN")]:
            obj = synthetic(name)
            data = serialize(obj, self.schema, confirmed=name)
            self.assertEqual(self.packet(key), data)
            self.assertEqual(obj, decode(data, self.schema))
            print(key, len(data), "bytes")

    def test_tc10_incompatible(self):
        for key in ("N09", "N10", "N11", "N13", "N14", "N15", "N21", "N29"):
            with self.subTest(case=key), self.assertRaises(Reject):
                decode(self.packet(key), self.schema)
        self.assertIsNone(decode(self.packet("N04"), self.schema)["utc"])

    def test_tc10_identity(self):
        for field in ("id", "boot", "session"):
            with self.assertRaisesRegex(Reject, "IDENTITY"):
                serialize(dict(synthetic("UNKNOWN"), **{field: "0"*32}), self.schema)

    def test_tc11_privacy(self):
        for key in ("Password", "token", "SSID", "rawConfig", "Status6", "calibration"):
            obj = synthetic("TTGO_T12")
            obj["sensors"][0][key] = "SYNTHETIC-CANARY"
            with self.assertRaisesRegex(Reject, "^SHAPE$"):
                serialize(obj, self.schema, confirmed="TTGO_T12")
        with self.assertRaisesRegex(Reject, "JSON"):
            decode(b'{"v":1,' + self.packet("N01")[1:], self.schema)

    def test_tc11_no_truncation(self):
        self.assertEqual(decode(self.packet("N16"), self.schema), synthetic("TTGO_T12"))
        self.assertEqual(len(self.packet("N16")), 896)
        with self.assertRaisesRegex(Reject, "OVERSIZE"):
            decode(self.packet("N15"), self.schema)
        obj = synthetic("SONOFF_4CH")
        size = len(self.packet("N02"))
        with self.assertRaisesRegex(Reject, "OVERSIZE"):
            serialize(obj, self.schema, confirmed=obj["profile"], space=size-1)
        self.assertEqual(len(serialize(obj, self.schema, confirmed=obj["profile"], space=size)), size)

    def test_tc12_ttgo(self):
        for q in ("VALID", "FAULT", "UNKNOWN", "UNCALIBRATED"):
            obj = synthetic("TTGO_T12")
            obj["sensors"][0]["quality"] = q
            metadata = decode(serialize(obj, self.schema, confirmed="TTGO_T12"), self.schema)
            self.assertEqual(metadata["channels"][1], {"id": 2, "role": "DISPLAY"})
            self.assertEqual(metadata["sensors"], [{"type":"HX711", "quality":q}])

    def test_tc13_unconfirmed(self):
        obj = synthetic("SONOFF_4CH")
        with self.assertRaisesRegex(Reject, "UNVERIFIED"):
            serialize(obj, self.schema)
        self.assertIsNone(decode(self.packet("N03"), self.schema)["channels"])
        obj["channels"].pop()
        with self.assertRaisesRegex(Reject, "CONFLICT"):
            serialize(obj, self.schema, confirmed="SONOFF_4CH")

    def test_tc14_drift(self):
        old = synthetic("TTGO_T12")
        self.assertEqual(review(old, dict(old, seq=2)), "UNCHANGED")
        self.assertEqual(review(old, decode(self.packet("N23"), self.schema)), "CAPABILITY_REVIEW")
        self.assertEqual(review(old, dict(old, gen=2)), "IDENTITY_REVIEW")
        for key in ("N12", "N28"):
            with self.assertRaisesRegex(Reject, "CONFLICT"):
                decode(self.packet(key), self.schema)
        self.assertEqual(wire(old), self.packet("N01"))


if __name__ == "__main__":
    unittest.main()
