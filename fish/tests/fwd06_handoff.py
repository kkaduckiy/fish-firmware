"""Software-only FWD-06 provenance, regression and traceability report."""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import subprocess
import sys
from zipfile import ZipFile

FW = Path(__file__).resolve().parents[2]
ROOT = FW.parent
RELEASE = ROOT / "release"
MATRIX = FW / "docs/firmware/enterprise-0.17.0"
FWDA = FW / "docs/firmware/autotest/enterprise-0.17.0"
MANIFEST = "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96"
SUITES = (
    "fwd01_identity.py", "fwd02_contract.py", "fwd03_lifecycle_test.py",
    "fwd05_compatibility.py",
)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def need(condition, reason):
    if not condition:
        raise SystemExit("FWD-06 BLOCKED: " + reason)


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], timeout=15)


def csv_rows(data):
    return list(csv.DictReader(io.StringIO(data.decode("utf-8-sig")), delimiter=";"))


def ids(text):
    return set(re.findall(r"FWD-TC-\d{2}", text))


def index(rows, column, prefix, count):
    indexed = {row[column]: row for row in rows}
    need(len(indexed) == len(rows) == count, prefix + " count / duplicates")
    need(list(indexed) == [f"{prefix}{n:02}" for n in range(1, count + 1)], prefix + " sequence")
    return indexed


def immutable(path, hashes):
    actual = path.read_bytes()
    rel = str(path.relative_to(FW))
    need(actual == git(FW, "show", "HEAD:" + rel), "modified canonical " + rel)
    hashes[rel] = sha(actual)
    return actual


def verified_log(path, checksums):
    need(path.name in checksums and checksums[path.name] == sha(path.read_bytes()),
         path.name + " archived digest")
    return path.read_text()


def integration_witness(name, required):
    data = (RELEASE / name).read_bytes()
    lines = data.decode().splitlines()
    run_ids = [line.removeprefix("run ") for line in lines if line.startswith("run ")]
    need(len(run_ids) == 1, name + " run identity")
    need(f"CLEANUP {run_ids[0]}" in lines, name + " isolated cleanup")
    need(all(any(line.startswith(prefix) for line in lines) for prefix in required),
         name + " expected PASS markers")
    return {"run": run_ids[0], "sha256": sha(data)}


def verdict(number):
    if number <= 2:
        return ("REVIEW_BASELINE", "L0 audit", "G0-0170/FWD-00.log", "Exact target qualification")
    if number <= 8:
        return ("PARTIAL", "Host identity model", "FWD-06-regression.log", "Accepted durable module, device migration")
    if number <= 14:
        return ("PARTIAL", "Synthetic profile and schema / host", "FWD-06-regression.log", "Actual Native producer and provenance")
    if number <= 20:
        return ("PARTIAL", "Host lifecycle model", "FWD-06-regression.log", "Native runtime and trusted session proof")
    if number <= 23:
        return ("PARTIAL", "Disposable Legacy TLS / server", "EIT-06-run.log; FWD-05-enterprise-legacy.log",
                "Actual firmware endpoint and credential lifecycle")
    if number == 24:
        return ("PARTIAL", "Portable Supervisor + model", "FWD-06-safety.log", "Actual publisher and physical timing")
    if number == 25:
        return ("BLOCKED", "Host model only", "FWD-04-host.log", "Accepted PIO build, heap, deadline, soak")
    if number in (26, 32):
        return ("BLOCKED", "L5 / gate", "docs/firmware/BLOCKERS.md", "Actual admitted build and HIL")
    if number <= 29:
        return ("PARTIAL", "Legacy, synthetic publisher and MON", "EIT-06-e16.log; EIT-06-run.log",
                "Device-applied persistence, Native/replacement proof")
    if number == 30:
        return ("PARTIAL", "Real Enterprise and synthetic Legacy", "EIT-06-run.log; FWDA-06-regression.log",
                "Joint run with accepted Native build")
    return ("REVIEW_HANDOFF", "L0 hashes and trace", "FWD-06-evidence.json", "Real build/target evidence")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--software-only", action="store_true", required=True)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    checksums = {}
    for line in (RELEASE / "Stage05-SHA256SUMS").read_text().splitlines():
        checksum, name = line.split(maxsplit=1)
        checksums[name] = checksum
    manifest_bytes = (RELEASE / "G1-manifest.json").read_bytes()
    need(sha(manifest_bytes) == MANIFEST, "approved G1 digest")
    manifest = json.loads(manifest_bytes)
    need(manifest["source"] == "synthetic" and manifest["hardware"] == "BLOCKED", "G1 source")
    with ZipFile(RELEASE / "Fish-0.17.0-G1-rc1.zip") as archive:
        for name in ("G1-CONTRACT.md", "G1-manifest.json", "G1-native.schema.json", "G1-cases.json"):
            need(archive.read(name) == (RELEASE / name).read_bytes(), "G1 release file " + name)
    subprocess.run([sys.executable, "-B", str(RELEASE / "G1-verify.py")],
                   cwd=RELEASE, check=True, timeout=30)
    need(len(manifest["cases"]) == 59, "approved vector count")

    hashes = {}
    tests = index(csv_rows(immutable(MATRIX / "test-cases.csv", hashes)), "Test ID", "FWD-TC-", 32)
    criteria = index(csv_rows(immutable(MATRIX / "acceptance-matrix.csv", hashes)), "AC ID", "FWD-AC-", 11)
    compatibility = index(csv_rows(immutable(MATRIX / "compatibility-matrix.csv", hashes)), "ID", "FWD-CMP-", 22)
    trace = index(csv_rows(immutable(MATRIX / "traceability.csv", hashes)), "Requirement", "FWD-R", 11)
    blockers = FW / "docs/firmware/BLOCKERS.md"
    immutable(blockers, hashes)
    old_at = csv_rows(immutable(FWDA / "existing-at-links.csv", hashes))
    at_ids = {row["Existing AT ID"] for row in old_at}
    need(at_ids == {f"AT-{n:03}" for n in range(1,23)}, "historical AT links")
    for ac, row in criteria.items():
        required = {key for key, test in tests.items() if test["AC"] == ac}
        need(required and ids(row["Required tests"]) == required, ac + " required tests")
        need(trace[row["Requirement"]]["AC"] == ac and ids(trace[row["Requirement"]]["Tests"]) == required,
             ac + " trace")
    for row in compatibility.values():
        need(ids(row["Tests"]) and ids(row["Tests"]) <= tests.keys(), row["ID"] + " trace")
        need(row["Firmware requirement"] in trace, row["ID"] + " requirement")

    archive_root = RELEASE / "fish-0.16.0"
    fwc_archive = archive_root / "fish-firmware-enterprise-0.16.0-openspec-package-v1.0.0.zip"
    fwat_archive = archive_root / "fish-firmware-enterprise-0.16.0-autotest-openspec-package-v1.0.0.zip"
    with ZipFile(fwc_archive) as archive:
        name = next(n for n in archive.namelist() if n.endswith("/enterprise-0.16.0/test-cases.csv"))
        reference = archive.read(name).decode("utf-8-sig")
    fwc_ids = set(re.findall(r"FWC-TC-\d{2}", reference))
    need(fwc_ids == {f"FWC-TC-{n:02}" for n in range(1,23)}, "historical FWC source")
    with ZipFile(fwat_archive) as archive:
        need(any(n.endswith("/enterprise-0.16.0/execution-matrix.csv") for n in archive.namelist()), "FWAT archive")
    for row in trace.values():
        need(set(re.findall(r"FWC-TC-\d{2}", row["Existing FWC refs (links only)"])) <= fwc_ids,
             row["Requirement"] + " FWC references")
        need(set(re.findall(r"AT-\d{3}", row["Existing AT candidate links"])) <= at_ids,
             row["Requirement"] + " AT references")

    legacy = verified_log(RELEASE / "FWD-05-enterprise-legacy.log", checksums)
    joint = verified_log(RELEASE / "EIT-05-run.log", checksums)
    need("5b378e546986a360d26d8f7dbd3035f599417773" in legacy and "typed ACK" in legacy
         and "partial SUBACK" in legacy, "preserved E16/Legacy regression")
    need("registered reconnect" in joint and "CLEANUP " in joint, "isolated Enterprise Legacy witness")
    integration = {
        "EIT-06-run.log": integration_witness(
            "EIT-06-run.log",
            ("PASS real TLS Legacy detection", "PASS one registration", "PASS archive seals"),
        ),
        "EIT-06-e16.log": integration_witness(
            "EIT-06-e16.log",
            ("PASS accepted 0.16 sources compiled", "PASS E16 real TLS"),
        ),
    }
    print("verified 11 AC / 32 TC / 22 CMP / 59 vectors; historical 22 FWC and 22 AT references")
    if args.dry_run:
        return

    log = RELEASE / "FWD-06-regression.log"
    checks = {}
    with log.open("w") as stream:
        for name in SUITES:
            run = subprocess.run([sys.executable, "-B", str(FW / "fish/tests" / name), "-v"],
                                 cwd=FW, text=True, capture_output=True, timeout=30, check=False)
            stream.write(f"\n--- {name} ---\n{run.stdout}{run.stderr}")
            need(run.returncode == 0, name + " host regression; see " + log.name)
            count = re.search(r"Ran (\d+) tests?", run.stderr)
            need(bool(count), name + " test count")
            checks[name] = int(count.group(1))
    output = RELEASE / "FWD-06-matrix.csv"
    with output.open("w", newline="", encoding="utf-8-sig") as file:
        writer = csv.writer(file, delimiter=";")
        writer.writerow(["Kind","ID","Label","Canonical status","Stage06 evidence status","Scope","Witness","Remaining","Linked cases","Hardware"])
        for key,row in tests.items():
            status,scope,witness,gap = verdict(int(key[-2:]))
            writer.writerow(["TC",key,row["Scenario"],row["Status"],status,scope,witness,gap,key,row["Physical admission"]])
        for kind, source, title, links, hardware in (
            ("AC",criteria,"Criterion","Required tests","Physical qualification"),
            ("CMP",compatibility,"Feature","Tests","Physical admission"),
        ):
            for key,row in source.items():
                linked = sorted(ids(row[links]))
                ratings = [verdict(int(test[-2:])) for test in linked]
                status = "BLOCKED" if all(r[0]=="BLOCKED" for r in ratings) else "OPEN_FOR_REVIEW"
                writer.writerow([kind,key,row[title],row["Verification"],status,
                                 "Linked case evidence below qualification",
                                 "; ".join(sorted({r[2] for r in ratings})),
                                 "; ".join(sorted({r[3] for r in ratings})),
                                 ", ".join(linked),row[hardware]])
    evidence = {
        "status":"REVIEW_SOFTWARE_ONLY",
        "firmware_commit":git(FW,"rev-parse","HEAD").decode().strip(),
        "firmware_branch":git(FW,"branch","--show-current").decode().strip(),
        "enterprise_commit":git(ROOT/"enterprise","rev-parse","HEAD").decode().strip(),
        "firmware_identity":{"observed_source_response":"0.4.0", "roadmap":"0.5.0",
                             "tasmota":"16.1.0", "target_env":"fish-esp8266-ttgo-t12",
                             "target_board_reference":"TTGO T12 ESP8266 v1.4", "actual_build":None},
        "canonical":hashes,"matrices":{"AC":11,"TC":32,"CMP":22,"AT":22,"FWC":22},
        "g1":{"sha256":MANIFEST,"contract":manifest["contract"],"synthetic_vectors":59},
        "firmware_regression":checks,
        "synthetic_integration": integration,
        "firmware_regression_sha256":sha(log.read_bytes()),
        "matrix_sha256":sha(output.read_bytes()),
        "prior":{"fwc_archive":sha(fwc_archive.read_bytes()),"fwat_archive":sha(fwat_archive.read_bytes()),
                 "legacy_log":checksums["FWD-05-enterprise-legacy.log"],"joint_log":checksums["EIT-05-run.log"]},
        "blocked":["actual Native", "device identity persistence", "target resource/build", "hardware TC26 and TC32"],
    }
    (RELEASE / "FWD-06-evidence.json").write_text(json.dumps(evidence,indent=2,ensure_ascii=False)+"\n")
    print("FWD host regression:",sum(checks.values()),"passed")


if __name__ == "__main__":
    main()
