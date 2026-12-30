"""Classify stage 05 integration evidence without rewriting canonical matrices."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess

FIRMWARE = Path(__file__).resolve().parents[2]
ROOT = FIRMWARE.parent
RELEASE = ROOT / "release"
BASE = "5b378e546986a360d26d8f7dbd3035f599417773"
MANIFEST = "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96"

def sha(path):
    return sha256(path.read_bytes()).hexdigest()

def need(value, message):
    if not value:
        raise SystemExit("BLOCKED: " + message)

def head(repo):
    return subprocess.check_output(["git","rev-parse","HEAD"], cwd=repo, text=True).strip()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--software-only",action="store_true",required=True)
    parser.add_argument("--dry-run",action="store_true")
    args = parser.parse_args()
    need(sha(RELEASE / "G1-manifest.json")==MANIFEST,"G1 manifest")
    matrix=FIRMWARE/"docs/firmware/autotest/enterprise-0.17.0/integration-matrix.csv"
    with matrix.open(encoding="utf-8-sig") as file:
        ids=[r["Integration ID"] for r in csv.DictReader(file,delimiter=";")]
    need(ids==[f"FWDA-INT-{n:02}" for n in range(1,10)],"canonical matrix")
    result=dict(scope="synthetic Legacy, actual isolated Enterprise",enterprise=head(ROOT/"enterprise"),
                firmware=head(FIRMWARE),baseline=BASE,matrix_sha256=sha(matrix),g1=MANIFEST)
    if args.dry_run:
        result.update(status="PREFLIGHT_ONLY",executed=False)
    else:
        logs=[RELEASE/"EIT-05-run.log",RELEASE/"FWD-05-enterprise-legacy.log", RELEASE/"FWD-05-legacy-vectors.log"]
        current, previous, vectors=[p.read_text() for p in logs]
        run=re.search(r"^run (eit05[0-9a-f]+)$",current,re.M)
        need(run and "CLEANUP " + run.group(1) in current and "TRACE " in current,"completed isolated current run")
        for marker in ("real TLS Legacy detection","registered reconnect","audit failure rollback","Chromium Notification Center"):
            need(any(line.startswith("PASS ") and marker in line for line in current.splitlines()),"missing "+marker)
        need(all(tag in previous for tag in (BASE,"typed ACK","broker restart","partial SUBACK")),"baseline source/regression")
        need("fail 0" in vectors,"Legacy vectors")
        verdicts = [
            "PASS synthetic Legacy and actual Enterprise",
            "BLOCKED real Native; host fixtures separately",
            "PARTIAL scoped MANUAL / DISCOVER_CONFIRM; automatic blocked",
            "PARTIAL duplicate and repeated receipt; Native identity blocked",
            "PARTIAL TLS exact routes, protected writes, no external notification",
            "PASS synthetic Legacy and actual monitoring",
            "PARTIAL E16 source parity and MON-12 fixtures; no device-applied persistence",
            "BLOCKED full duration, resource budget and production recovery",
            "PARTIAL logical route revoke and duplicate; actual credential lifecycle blocked",
        ]
        result.update(status="REVIEW_LEGACY_ONLY",run=run.group(1),rows=dict(zip(ids,verdicts)),
                      evidence={p.name:sha(p) for p in logs})
    print(json.dumps(result,ensure_ascii=False,indent=2))

if __name__=="__main__":
    main()
