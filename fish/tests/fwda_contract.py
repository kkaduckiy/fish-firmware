#!/usr/bin/env python3
"""FWDA-01. Offline G1 contract tests only. No device or network adapter."""
import contextlib
import copy
import csv
import fcntl
import hashlib
import io
import json
from pathlib import Path
import random
import signal
import subprocess
import sys
import time
import uuid

ROOT = Path(__file__).resolve().parents[2]
RELEASE = ROOT.parent / "release"
MATRIX = ROOT / "docs/firmware/autotest/enterprise-0.17.0/execution-matrix.csv"
MANIFEST = "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96"
OPTIONS = ["--scope", "synthetic", "--namespace", "B1/F1"]
NATIVE = "tele/Fixture-N/FISH_DISCOVERY"
LEGACY = {"tele/Fixture-A/STATE", "tele/Fixture-A/SENSOR"}
SEED = 17001
LEVELS = [f"FWDA-EX-{i:02}-L{level}" for i in range(9, 14)
          for level in ([0, 1, 2] if i == 11 else [0, 1])]


class Gate(Exception):
    """Only constant codes, never input or exception contents."""


def require(ok, code):
    if not ok:
        raise Gate(code)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def wire(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode()


def clean_pairs(pairs):
    obj = dict(pairs)
    if len(pairs) != len(obj):
        raise ValueError("duplicate")
    return obj


def no_constant(_):
    raise ValueError("nonfinite")


def parse(data):
    return json.loads(data.decode("utf-8"), object_pairs_hook=clean_pairs,
                      parse_constant=no_constant)


def load_inputs(lock):
    raw = lock.read(65537)
    require(sha(raw) == MANIFEST, "MANIFEST_HASH")
    m = parse(raw)
    require(m["contract"] == "G1-1.0.0-rc.1" and m["source"] == "synthetic"
            and m["hardware"] == "BLOCKED", "SOURCE")

    def content(name, field):
        data = (RELEASE / name).read_bytes()
        require(sha(data) == m[field], "INPUT_HASH")
        return parse(data)

    from jsonschema import Draft7Validator
    schema = content("G1-native.schema.json", "schemaSha256")
    Draft7Validator.check_schema(schema)
    cases = content("G1-cases.json", "casesSha256")
    ids = {f"{p}{i:02}" for p, n in (("L", 28), ("N", 31)) for i in range(1, n + 1)}
    require(len(cases) == len(m["cases"]) == 59 and
            {c["case"] for c in cases} == ids, "COVERAGE")
    for c, h in zip(cases, m["cases"]):
        payload = c["payload"].encode()
        require(c["source"] == "synthetic" and c["case"] == h["id"]
                and c["bytes"] == len(payload)
                and sha(payload) == c["sha256"] == h["payloadSha256"]
                and sha(wire(c)) == h["caseSha256"], "VECTOR_HASH")
    with MATRIX.open(encoding="utf-8-sig", newline="") as f:
        rows = [r[0] for r in csv.reader(f, delimiter=";") if r[5] == "FWDA-01"]
    require(sorted(rows) == LEVELS, "EXECUTION_MATRIX")
    return Draft7Validator(schema), {c["case"]: c for c in cases}


def shape(validator, data):
    """Test-only schema verdict. Never emits payload or validation exceptions."""
    try:
        value = parse(data)
    except (ValueError, RecursionError):
        return False
    return validator.is_valid(value)


def golden(v, cases):
    for key, c in cases.items():
        e = c["expected"]
        require(not any(e[f] for f in ("controllerDelta", "bindingDelta",
                    "feederDelta", "commandCount", "auto", "physicalActuation")),
                "UNSAFE_ORACLE")
        if key[0] == "N":
            b = c["payload"].encode()
            require(c["topic"] == NATIVE and shape(v, b) == c["nativeSchema"],
                    "SCHEMA_VERDICT")
            if e["decision"] == "PENDING":
                x = parse(b)
                require((x["id"], x["gen"], x["configRev"], x["groups"]) ==
                        (e["deviceClaim"], e["generation"], e["configRev"], e["groups"]),
                        "NATIVE_PROJECTION")
        elif e["advanceSeen"]:
            require(c["topic"] in LEGACY, "LEGACY_ROUTE")
    sample = json.loads(cases["N01"]["payload"])
    require(shape(v, wire(sample)) and sample["protocol"] == "fish.discovery/1"
            and sample["time"] == "SYNCED" and sample["utc"] == 1800000000
            and sample["groups"] == [{"kind": k, "periodS": 60}
                                     for k in ("STATE", "SENSOR")], "CONTROL")
    require(cases["N29"]["context"]["sourceAction"] == "SUPPRESS_NO_PUBLISH"
            and cases["N29"]["bytes"] == 0, "CORRUPT_STORE_ORACLE")


def malformed(v, cases):
    base = json.loads(cases["N01"]["payload"])
    for b in (b"\xff", b"{", b'{"v":1,"v":2}', b"null", b"NaN",
              b"[" * 32 + b"0" + b"]" * 32):
        require(not shape(v, b), "MALFORMED")
    for key in base:
        require(not shape(v, wire({k: x for k, x in base.items() if k != key})),
                "MISSING_KEY")
    for key, val in (("v", True), ("v", 2), ("id", "a" * 33), ("seq", 0),
                     ("gen", 2**32), ("configRev", -1), ("profile", "OTHER"),
                     ("channels", [{"id": 1, "role": "FEEDER"}]),
                     ("groups", [{"kind": "STATE", "periodS": 3601}]),
                     ("fw", "x" * 33), ("display", []), ("extra", {})):
        require(not shape(v, wire(dict(base, **{key: val}))), "MUTATION")
    for key in ("L06", "L07", "L16", "L20"):
        require(cases[key]["topic"] not in LEGACY and
                cases[key]["expected"]["decision"] == "DENY", "FOREIGN_TOPIC")
    rng = random.Random(SEED)
    for _ in range(256):
        candidate = copy.deepcopy(base)
        k = rng.choice(("gen", "seq", "configRev", "utc"))
        candidate[k] = rng.choice((-rng.randint(1, 1000),
                                   2**32 + rng.getrandbits(16), True, "1", {}))
        require(not shape(v, wire(candidate)), "SEEDED_RANGE")
    require(shape(v, wire(dict(base, fw="x" * 32, gen=2**32-1))), "MAX_VALID")


def privacy(v, cases):
    base = json.loads(cases["N01"]["payload"])
    capture = io.StringIO()
    with contextlib.redirect_stdout(capture), contextlib.redirect_stderr(capture):
        for key in ("login", "token", "privateKey", "Wifi", "password", "rawConfig"):
            marker = "SYNTHETIC_" + key
            for value in (dict(base, **{key: marker}),
                          dict(base, sensors=[dict(base["sensors"][0], **{key: marker})])):
                require(not shape(v, wire(value)), "CANARY_ACCEPTED")
            require(marker not in capture.getvalue(), "CANARY_LOGGED")
    for key, size in (("N15", 897), ("N16", 896), ("L25", 4097), ("L26", 4096)):
        c = cases[key]
        limit = 896 if key.startswith("N") else 4096
        require(len(c["payload"].encode()) == size and
                (size > limit) == (c["expected"]["decision"] == "OVERSIZE"), "SIZE")
    require(cases["L13"]["expected"]["decision"] == "REJECT", "LEGACY_PRIVACY")


def ttgo(v, cases):
    n = cases["N01"]
    p = json.loads(n["payload"])
    require(p["profile"] == "TTGO_T12" and p["display"] == "OLED"
            and p["channels"] == [{"id": 1, "role": "ACTUATOR"},
                                  {"id": 2, "role": "DISPLAY"}]
            and n["expected"]["reportedRoles"] == ["ACTUATOR", "DISPLAY"], "TTGO")
    require(p["sensors"] == [{"type": "HX711", "quality": "UNCALIBRATED"}],
            "HX711_QUALITY")
    for sensors in (None, [], [{"type": "HX711", "quality": "FAULT"}]):
        require(shape(v, wire(dict(p, sensors=sensors))), "SENSOR_UNKNOWN")
    require(not shape(v, wire(dict(p, sensors=[dict(p["sensors"][0], WeightRaw=1)]))),
            "RAW_IN_ANNOUNCEMENT")
    require(cases["N12"]["expected"]["decision"] == "CONFLICT"
            and cases["N28"]["expected"]["decision"] == "CONFLICT", "ROLE_CONFLICT")
    for key in ("L02", "L03"):
        c = cases[key]
        weight = json.loads(c["payload"])["HX711"]["Weight"]
        grams = weight * 1000 if c["context"]["weightUnit"] == "kg" else None
        require(grams == c["expected"]["weightG"], "WEIGHT_UNIT")


def sonoff(v, cases):
    n = cases["N02"]
    p = json.loads(n["payload"])
    require(p["profile"] == "SONOFF_4CH" and p["channels"] ==
            [{"id": i, "role": "ACTUATOR"} for i in range(1, 5)]
            and n["expected"]["candidateDelta"] == 1
            and n["expected"]["reportedRoles"] == ["ACTUATOR"] * 4, "SONOFF")
    p["channels"].append({"id": 5, "role": "ACTUATOR"})
    require(not shape(v, wire(p)), "EXTRA_CHANNEL")
    for key in ("L01", "L17", "N03"):
        e = cases[key]["expected"]
        require(e["reportedRoles"] is None and e["reportedProfile"] == "UNKNOWN"
                and e["trust"] == "REVIEW", "UNKNOWN_NOT_BOUND")


def interrupt(*_):
    raise InterruptedError


def main(args):
    report = dict(stage="FWDA-01", level="L0", runId=str(uuid.uuid4()),
                  seed=SEED, manifest=MANIFEST, hardware="BLOCKED", source="synthetic",
                  startedMs=time.time_ns() // 1000000,
                  rows={k: "NOT_RUN" for k in LEVELS})
    status = 2
    try:
        require(args in (OPTIONS, OPTIONS + ["--dry-run"]), "DENY_SCOPE_OR_TARGET")
        signal.signal(signal.SIGTERM, interrupt)
        signal.signal(signal.SIGALRM, interrupt)
        signal.alarm(20)
        with (RELEASE / "G1-manifest.json").open("rb") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            report["head"] = subprocess.check_output(
                ["git", "rev-parse", "HEAD"], cwd=ROOT, text=True,
                stderr=subprocess.DEVNULL, timeout=3).strip()
            report["runnerSha256"] = sha(Path(__file__).read_bytes())
            v, cases = load_inputs(lock)
            report.update(vectors=len(cases), namespace="B1/F1")
            if args == OPTIONS:
                for i, check in enumerate((golden, malformed, privacy, ttgo, sonoff), 9):
                    key = f"FWDA-EX-{i:02}-L0"
                    report["rows"][key] = "FAIL"
                    check(v, cases)
                    report["rows"][key] = "PASS"
                for k in LEVELS:
                    if k.endswith("L1"):
                        report["rows"][k] = "BLOCKED: no approved product serializer/profile"
                    if k.endswith("L2"):
                        report["rows"][k] = "BLOCKED: no approved target build evidence"
                report["result"] = "PASS_L0_ONLY"
            else:
                report["result"] = "PREFLIGHT_ONLY"
            status = 0
    except Gate as err:
        report["result"] = str(err)
        status = 1 if "FAIL" in report["rows"].values() else 2
    except (InterruptedError, KeyboardInterrupt):
        report["result"] = "INTERRUPTED"
        status = 130
    except BlockingIOError:
        report["result"] = "BUSY"
    except Exception as err:
        report["result"] = "ABORT_" + type(err).__name__
        status = 1
    finally:
        signal.alarm(0)
        report["finishedMs"] = time.time_ns() // 1000000
        print(json.dumps(report, sort_keys=True))
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
