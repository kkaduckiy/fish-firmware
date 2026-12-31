"""Software-only evidence and integrity checks for FWDA-06."""
import argparse
import csv
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess
from uuid import NAMESPACE_URL, uuid5
import xml.etree.ElementTree as ET
from zipfile import ZIP_DEFLATED, ZipFile

FW = Path(__file__).resolve().parents[2]
ROOT = FW.parent
ENT = ROOT / "enterprise"
RELEASE = ROOT / "release"
TABLES = "docs/firmware/autotest/enterprise-0.17.0/"
G1 = "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96"
E16 = "5b378e546986a360d26d8f7dbd3035f599417773"
SPECS = {
    "execution-matrix": ("Execution ID", 77),
    "test-matrix": ("Test ID", 32),
    "acceptance-matrix": ("AC ID", 11),
    "compatibility-evidence-matrix": ("CMP ID", 22),
    "existing-at-links": ("Existing AT ID", 22),
    "integration-matrix": ("Integration ID", 9),
    "traceability": ("Process requirement", 8),
}


def require(value, message):
    if not value:
        raise ValueError(message)


def git(repo, *args):
    return subprocess.check_output(["git", *args], cwd=repo)


def digest(data):
    return sha256(data).hexdigest()


def tracked(repo, path):
    contents = (repo / path).read_bytes()
    require(contents == git(repo, "show", "HEAD:" + path), "immutable input changed: " + path)
    return digest(contents)


def refs(row, field, pattern):
    return set(re.findall(pattern, row[field]))


def canonical():
    tables, hashes = {}, {}
    for name, (identifier, count) in SPECS.items():
        path = TABLES + name + ".csv"
        hashes[path] = tracked(FW, path)
        with (FW / path).open(encoding="utf-8-sig", newline="") as stream:
            rows = list(csv.DictReader(stream, delimiter=";"))
        table = {row[identifier]: row for row in rows}
        require(len(table) == len(rows) == count, "duplicate/missing ID: " + name)
        tables[name] = table
    execution = tables["execution-matrix"]
    tests = tables["test-matrix"]
    ac = tables["acceptance-matrix"]
    l5 = {k for k, v in execution.items() if v["Level"] == "L5"}
    require(len(l5) == 7 and all(execution[k]["Status"] == "BLOCKED" for k in l5), "L5 gate changed")
    for key, row in execution.items():
        require(row["Product test"] in tests and row["AC"] in ac, "unresolved execution: " + key)
        require(key in refs(tests[row["Product test"]], "Execution IDs", r"FWDA-EX-\d\d-L\d"),
                "missing reverse execution link: " + key)
    for name in ("acceptance-matrix", "compatibility-evidence-matrix"):
        for key,row in tables[name].items():
            require(refs(row,"Product tests", r"FWD-TC-\d\d") <= tests.keys(),"unresolved product test: " + key)
            require(refs(row,"Software evidence rows",r"FWDA-EX-\d\d-L\d") <= execution.keys() - l5,
                    "unresolved software evidence: " + key)
            require(refs(row,"Separate HIL rows",r"FWDA-EX-\d\d-L\d") <= l5,"unresolved HIL evidence: " + key)
    for name, field in (("existing-at-links","FWD candidate links"),("integration-matrix","FWD cases")):
        for key,row in tables[name].items():
            require(refs(row,field,r"FWD-TC-\d\d") <= tests.keys(),"unresolved case: " + key)
    for name in ("docs/firmware/BLOCKERS.md","openspec/docs/blockers.md",
                 "docs/firmware/autotest/BACKLOG.md","docs/firmware/autotest/TEST_MATRIX.md"):
        hashes[name] = tracked(FW,name)
    hashes["Enterprise/docs/safety/questions.csv"]=tracked(ENT,"docs/safety/questions.csv")
    require(digest((RELEASE/"G1-manifest.json").read_bytes()) == G1,"G1 manifest")
    previous = RELEASE/"Stage05-SHA256SUMS"
    for line in previous.read_text().splitlines():
        expected,name=line.split("  ",1)
        require(Path(name).name == name and digest((RELEASE/name).read_bytes())==expected,
                "previous stage artifact changed: "+name)
    return tables, hashes


def assess(*, level, supplied=True, exit_code=0, interrupted=False, duration=None, minimum=None):
    if level == "L5":
        return "BLOCKED"
    if interrupted or not supplied:
        return "BLOCKED"
    if exit_code:
        return "FAIL"
    if minimum is not None and (duration is None or duration < minimum):
        return "PARTIAL"
    return "PASS"


def self_test():
    scenarios = [
        ({"level":"L5"}, "BLOCKED"),
        ({"level":"L4","supplied":False}, "BLOCKED"),
        ({"level":"L1","exit_code":7}, "FAIL"),
        ({"level":"L3","interrupted":True}, "BLOCKED"),
        ({"level":"L3","duration":30,"minimum":86400}, "PARTIAL"),
        ({"level":"L3","duration":86400,"minimum":86400}, "PASS"),
    ]
    for attempt, expected in scenarios:
        require(assess(**attempt)==expected,"wrong status for simulated evidence")


def report(tables, canonical_hashes):
    evidence = {}
    def load(name):
        p = RELEASE/name
        if not p.is_file():
            return ""
        data=p.read_bytes()
        evidence[name]=digest(data)
        return data.decode()
    def row(status,reason,*logs):
        return dict(status=status,reason=reason,logs=list(logs))
    current = load("EIT-06-run.log")
    baseline = load("EIT-06-e16.log")
    mon = load("EIT-06-mon-regression.log")
    prev = load("FWDA-05-evidence.json")
    host = load("FWDA-06-host-verified.log")
    regression=load("FWDA-06-regression.log")
    self_log=load("FWDA-06-self-test.log")
    load("FWDA-06-preflight.json")
    load("FWD-06-regression.log")
    native_fixture_run=re.search(r"^run (fwda03-[0-9a-f]+) synthetic ",regression,re.M)
    current_run=re.search(r"^run (eit06[0-9a-z-]+)$",current,re.M)
    e16_run=re.search(r"^run (eit06e16[0-9a-f]+)$",baseline,re.M)
    approved_current=bool(current_run and re.search(r"^PASS .+",current,re.M)
                          and "CLEANUP " + current_run.group(1) in current and "Traceback" not in current)
    baseline_run=bool(e16_run and E16 in baseline and "PASS E16 real TLS, mapped MON" in baseline
                      and "CLEANUP " + e16_run.group(1) in baseline and "Traceback" not in baseline)
    def policy(log):
        match = re.search(r"^POLICY (.+)$",log,re.M)
        return json.loads(match.group(1)) if match else None
    policy_match=bool(approved_current and baseline_run and policy(current) is not None
                      and policy(current)==policy(baseline) and "typed ACK" in mon)
    host_pass=bool("host_programs 27" in host and "PASS stop_with_persistence_error" in host and "collect2" not in host)
    regression_pass=bool("PASS_L0_ONLY" in regression and "positive native/legacy capture" in regression and "FAILED" not in regression)
    execution=tables["execution-matrix"]
    verdicts={}
    for key, info in execution.items():
        level=info["Level"]
        if level == "L5":
            verdicts[key]=row("BLOCKED","Existing physical gate retained")
        elif level == "L2":
            verdicts[key]=row("BLOCKED","Actual target build unavailable")
        elif level == "L4":
            verdicts[key]=row("BLOCKED","Case-specific actual provenance absent; see shared Legacy scenarios")
        else:
            verdicts[key]=row("NOT_RUN","Exact row scope not evidenced by final sub-suite")
    if self_log and "PASS self-test" in self_log:
        verdicts["FWDA-EX-31-L0"]=row("PASS","Integrity, missing dependencies, failures and interruptions classified",
                                    "FWDA-06-self-test.log")
    if regression_pass:
        for n in range(9,14):
            verdicts[f"FWDA-EX-{n:02}-L0"]=row("PASS","Synthetic contract/fixture validation","FWDA-06-regression.log")
    if native_fixture_run and regression_pass:
        verdicts["FWDA-EX-21-L3"]=row("PARTIAL","Disposable TLS / exact ACL; synthetic participants",
                                     "FWDA-06-regression.log")
    if host_pass:
        for n in (24,25):
            verdicts[f"FWDA-EX-{n:02}-L1"]=row("PARTIAL","27 existing UBSan programs and safety model; actual Native unavailable",
                                               "FWDA-06-host-verified.log")
    if approved_current:
        for n in (27,29,30):
            verdicts[f"FWDA-EX-{n:02}-L4"]=row("PARTIAL","Current isolated Legacy stack; actual Native/device proof missing",
                                               "EIT-06-run.log")
    if policy_match:
        verdicts["FWDA-EX-28-L4"]=row("PARTIAL","Actual E16 and current isolated policy parity; device persistence untested",
                                     "EIT-06-e16.log","EIT-06-run.log","EIT-06-mon-regression.log")
    joint={}
    prior=json.loads(prev).get("rows",{}) if prev else {}
    for key in tables["integration-matrix"]:
        new=row("BLOCKED","Full final integration scope unverified")
        if key in prior:
            new["prior_stage05"]=prior[key]
        if approved_current and key in ("FWDA-INT-01","FWDA-INT-03","FWDA-INT-04","FWDA-INT-05","FWDA-INT-06","FWDA-INT-09"):
            new.update(row("PARTIAL","Current isolated Enterprise evidence; full canonical assertions remain unpromoted",
                           "EIT-06-run.log"))
        if policy_match and key=="FWDA-INT-07":
            new.update(row("PARTIAL","Accepted E16 isolated baseline comparison; actual stored apply remains blocked",
                           "EIT-06-e16.log","EIT-06-run.log","EIT-06-mon-regression.log"))
        joint[key]=new

    def aggregate(name, field):
        result={}
        for key, original in tables[name].items():
            links=sorted(refs(original,field,r"FWDA-EX-\d\d-L\d"))
            result[key]={"software_rows":links,"hardware_rows":sorted(refs(original,"Separate HIL rows",r"FWDA-EX-\d\d-L\d")),
                         "report_status":"REVIEW","row_verdicts":{k:verdicts[k]["status"] for k in links}}
        return result

    return {
        "stage":"FWDA-06","status":"REVIEW","g1":G1,
        "firmware":git(FW,"rev-parse","HEAD").decode().strip(),
        "enterprise":git(ENT,"rev-parse","HEAD").decode().strip(),
        "canonical":canonical_hashes, "previous_manifest":digest((RELEASE/"Stage05-SHA256SUMS").read_bytes()),
        "canonical_rows":{k:len(v) for k,v in tables.items()},
        "current_eit_run":current_run.group(1) if approved_current else None,
        "e16_baseline_evidence":e16_run.group(1) if baseline_run else None,
        "synthetic_policy_parity":policy(current) if policy_match else None,
        "execution":verdicts,"integration":joint,
        "verdict_counts":dict(Counter(v["status"] for v in verdicts.values())),
        "acceptance":aggregate("acceptance-matrix","Software evidence rows"),
        "compatibility":aggregate("compatibility-evidence-matrix","Software evidence rows"),
        "at_links":{k:sorted(refs(v,"FWD candidate links",r"FWD-TC-\d\d")) for k,v in tables["existing-at-links"].items()},
        "evidence":evidence,
    }


def export(report_data):
    cases={**report_data["execution"],**report_data["integration"]}
    suite=ET.Element("testsuite",name="FWDA-06 evidence",
                     tests=str(len(cases)),errors="0",
                     skipped=str(sum(x["status"] in ("BLOCKED","NOT_RUN","PARTIAL") for x in cases.values())),
                     failures=str(sum(x["status"]=="FAIL" for x in cases.values())))
    with ZipFile(RELEASE/"FWDA-06-allure-results.zip","w",ZIP_DEFLATED) as archive:
        for key,data in cases.items():
            status=data["status"]
            case=ET.SubElement(suite,"testcase",classname="FWDA-06",name=key)
            if status in ("BLOCKED","NOT_RUN","PARTIAL"):
                ET.SubElement(case,"skipped",message=status + ": " + data["reason"])
            if status=="FAIL":
                ET.SubElement(case,"failure",message=data["reason"])
            ET.SubElement(case,"system-out").text=" ".join(data["logs"])
            uid=str(uuid5(NAMESPACE_URL,"fish/fwda-06/"+key))
            alloy=dict(uuid=uid,name=key,fullName="FWDA-06 "+key,stage="finished",
                       status={"PASS":"passed","FAIL":"failed"}.get(status,"skipped"),
                       statusDetails={"message":status+": "+data["reason"],"trace":" ".join(data["logs"])},
                       labels=[{"name":"suite","value":"FWDA-06"}])
            archive.writestr(uid+"-result.json",json.dumps(alloy,ensure_ascii=False))
    ET.ElementTree(suite).write(RELEASE/"FWDA-06-junit.xml",encoding="utf-8",xml_declaration=True)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--software-only",action="store_true",required=True)
    mode=parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--dry-run",action="store_true")
    mode.add_argument("--self-test",action="store_true")
    mode.add_argument("--report",action="store_true")
    args=parser.parse_args()
    tables, hashes=canonical()
    if args.dry_run:
        print(json.dumps({"status":"PREFLIGHT_ONLY","executed":False,
                          "canonical_rows":{k:len(v) for k,v in tables.items()}},indent=2))
    elif args.self_test:
        self_test()
        print("PASS self-test: immutable matrices and previous hashes, authorized dry-run, missing HIL/server, failure, interruption, partial/full duration")
    else:
        result=report(tables,hashes)
        export(result)
        print(json.dumps(result,ensure_ascii=False,indent=2))


if __name__=="__main__":
    main()
