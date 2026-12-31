"""Synthetic-only exact-route proof through disposable Mosquitto, no target input."""
from base64 import b64encode
from hashlib import sha256
import importlib.util
import json
import os
from pathlib import Path
import secrets
import subprocess
import sys
import uuid

root = Path(__file__).resolve().parents[3]
release = root / "release"
if sys.argv[1:] != ["--software-only"] or any(
    os.environ.get(key) for key in ("DOCKER_HOST", "DOCKER_CONTEXT", "MQTT_URL", "FISH_HIL")
):
    sys.exit("REFUSED: only --software-only and no target overrides")
manifest_bytes = (release / "G1-manifest.json").read_bytes()
if sha256(manifest_bytes).hexdigest() != "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96":
    sys.exit("REFUSED: manifest mismatch")
manifest = json.loads(manifest_bytes)
vectors = (release / "G1-cases.json").read_bytes()
if sha256(vectors).hexdigest() != manifest["casesSha256"]:
    sys.exit("REFUSED: case digest mismatch")
reference = next(v for v in json.loads(vectors) if v["case"] == "N01")
if reference["source"] != "synthetic" or reference["topic"] != "tele/Fixture-N/FISH_DISCOVERY":
    sys.exit("REFUSED: wrong dataset")
spec = importlib.util.spec_from_file_location("eit01_tls", root / "enterprise/tests/telemetry/eit01.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
files = module.tls()
passwords = {user: secrets.token_hex(24) for user in ("publisher", "observer", "foreign", "legacy")}
files["passwords"] = "".join(f"{u}:{p}\n" for u, p in passwords.items()).encode()
files["native"] = reference["payload"].encode()
files["acl"] = b"""user publisher
topic write tele/Fixture-N/FISH_DISCOVERY
user observer
topic read tele/Fixture-N/FISH_DISCOVERY
topic read tele/Fixture-A/STATE
user legacy
topic write tele/Fixture-A/STATE
user foreign
"""
files["broker.conf"] = b"""listener 8883 127.0.0.1
allow_anonymous false
password_file /work/passwords
acl_file /work/acl
certfile /work/cert
keyfile /work/key
cafile /work/ca
persistence false
log_type all
log_dest stdout
"""
boilerplate = []
for name, data in files.items():
    encoded = b64encode(data).decode()
    boilerplate.append(f"echo '{encoded}' | base64 -d > '{name}'")
for name, value in passwords.items():
    boilerplate.append(f"{name}='{value}'")
script = "\n".join(["set -eu", "umask 077", "cd /work", *boilerplate]) + "\n" + r"""
mosquitto_passwd -U passwords
mosquitto -c broker.conf > trace 2>&1 &
broker_pid=$!
trap 'kill "$broker_pid" 2>/dev/null || true' EXIT
count=0
while ! grep -q 'mosquitto version .* running' trace; do
  count=$((count+1)); test "$count" -lt 100
  sleep .05
done
native=tele/Fixture-N/FISH_DISCOVERY
state=tele/Fixture-A/STATE
pub() { mosquitto_pub -h broker -p 8883 --cafile ca -u "$1" -P "$2" -i "$3" -q 1 -t "$4" -m "$5"; }
deny() { if "$@" > /dev/null 2>&1; then echo 'FAIL expected TLS/auth refusal'; exit 1; fi; }
deny mosquitto_pub -h broker -p 8883 --cafile wrong -u publisher -P "$publisher" -t "$native" -m bad
deny mosquitto_pub -h wrongbroker -p 8883 --cafile ca -u publisher -P "$publisher" -t "$native" -m bad
deny mosquitto_pub -h broker -p 8883 --cafile ca -u publisher -P invalid -t "$native" -m bad
mosquitto_sub -h broker -p 8883 --cafile ca -u observer -P "$observer" -i capture -q 1 -t "$native" -t "$state" -C 2 -W 12 -v > captured &
capture=$!
count=0
while ! grep -q 'Sending SUBACK to capture' trace; do
  count=$((count+1)); test "$count" -lt 100
  sleep .05
done
pub foreign "$foreign" denied-foreign "$native" foreign
pub publisher "$publisher" denied-case tele/fixture-N/FISH_DISCOVERY bad-case
pub publisher "$publisher" denied-command cmnd/Fixture-N/POWER bad-command
pub observer "$observer" denied-reader "$native" bad-reader
mosquitto_pub -h broker -p 8883 --cafile ca -u publisher -P "$publisher" -i native-positive -q 0 -t "$native" -f native
pub legacy "$legacy" legacy-positive "$state" '{"UptimeSec":98}'
wait "$capture"
grep -q "^$native " captured
grep -q "^$state " captured
test "$(wc -l < captured)" -eq 2
grep "^$native " captured | cut -d' ' -f2- | tr -d '\n' > received
cmp native received
for source in denied-foreign denied-case denied-command denied-reader; do
  grep -q "Denied PUBLISH from $source" trace
done
grep -q 'Received PUBLISH from native-positive (d0, q0, r0' trace
echo 'PASS synthetic payload byte equality, positive native/legacy capture, QoS0 and retain=false'
echo 'PASS wrong CA/host/password and exact ACL denial for foreign/case/reader/command'
"""
name = "fwda03-" + uuid.uuid4().hex[:12]
lifecycle = module.Lifecycle(name, "firmware", root / "firmware" / "test-artifacts" / name,
                             raw=True, timeout=60, capture_python=True)
ownership = {**lifecycle.labels, lifecycle.key: name}
docker = ["docker", "--host", "unix:///var/run/docker.sock"]
cmd = docker + ["run", "-i", "--name", name,
                *[part for key, value in ownership.items() for part in ("--label", f"{key}={value}")],
                "--pull=never", "--network", "none", "--read-only", "--user", "1883:1883",
                "--tmpfs", "/tmp:mode=1777", "--tmpfs", "/work:mode=1777", "--tmpfs", "/mosquitto/data",
                "--tmpfs", "/mosquitto/log", "--add-host", "broker:127.0.0.1",
                "--add-host", "wrongbroker:127.0.0.1", "--entrypoint", "sh",
                "eclipse-mosquitto:2.0.22", "-s"]
with lifecycle:
    result = subprocess.run(cmd, input=script, text=True, capture_output=True, timeout=45)
    if result.returncode:
        # Keep output bounded and never echo process input or credentials.
        message = result.stderr[-700:]
        for value in passwords.values():
            message = message.replace(value, "[redacted]")
        sys.exit("FAIL isolated broker checks. " + message)
    print("run", name, "synthetic", reference["case"], reference["sha256"])
    print(result.stdout.strip())
