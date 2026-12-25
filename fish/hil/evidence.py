"""Local exclusive lock and portable evidence; never record credentials."""
import contextlib
import json
import os
import shutil
import tempfile
import urllib.request
import uuid
import xml.etree.ElementTree as ET
from pathlib import Path

class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None

@contextlib.contextmanager
def device_lock(host):
    path = Path(tempfile.gettempdir()) / ("fish-hil-" + host + ".lock")
    try:
        fd = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
    except FileExistsError:
        raise RuntimeError("Device lock exists; verify owner before removal") from None
    try:
        os.write(fd, str(os.getpid()).encode())
        yield
    finally:
        os.close(fd)
        path.unlink()

def finish(out, result, error, mode, build, duration, stress):
    data = dict(result=result, error=error, mode=mode, duration_seconds=duration,
                stress=stress, build_sha256=build, exit_code=0 if result=="PASS" else 1)
    (out/"result.json").write_text(json.dumps(data, indent=2), encoding="utf-8")
    suite = ET.Element("testsuite", tests="1", failures=str(int(result=="FAIL")),
                       skipped=str(int(result=="CANCELLED")))
    case = ET.SubElement(suite, "testcase", name=mode, time=str(duration))
    if result != "PASS":
        ET.SubElement(case, "failure" if result=="FAIL" else "skipped", message=error or result)
    ET.ElementTree(suite).write(out/"junit.xml", encoding="utf-8", xml_declaration=True)
    allure = out/"allure-results"
    allure.mkdir()
    uid = str(uuid.uuid4())
    attachments = []
    for name in ("events.jsonl", "result.json", "stability.csv", "stability-summary.json", "soak.csv", "soak-summary.json", "calibration-checkpoint.json", "fault-recovery.json", "fault-before.json", "power-before.json", "power-cycle.json", "lifecycle-guards.json", "virtual-hil.json", "restart-before.json", "restart-recovery.json", "network-baseline.json"):
        if (out/name).exists():
            target = uid+"-"+name
            shutil.copyfile(out/name, allure/target)
            attachments.append(dict(name=name, source=target, type="application/json" if name.endswith(".json") else "text/plain"))
    (allure/(uid+"-result.json")).write_text(json.dumps(dict(uuid=uid, name=mode,
        status={"PASS":"passed","FAIL":"failed","CANCELLED":"skipped"}[result],
        statusDetails={"message":error}, attachments=attachments)), encoding="utf-8")
    shutil.make_archive(str(out), "zip", out)
