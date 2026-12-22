"""Actual subprocess/host file tests. No network, GPIO, production path or hardware."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

BINARY = sys.argv[1]
FIXTURES = Path(__file__).parent / "fixtures"
CMDS = json.loads((FIXTURES / "commands.json").read_text())
EXPECTED = json.loads((FIXTURES / "expected.json").read_text())


def subset(actual, expected):
    for key, value in expected.items():
        assert actual[key] == value, (key, actual[key], value)


def start(directory, boot):
    child = subprocess.Popen(
        [BINARY, "--fixture-only", directory, "--run", boot],
        stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, text=True, bufsize=1
    )
    return child


def read(child):
    value = child.stdout.readline()
    assert value, f"fixture exited: {child.poll()}"
    return json.loads(value)


def ask(child, message):
    line = json.dumps(message, separators=(",", ":")) if isinstance(message, dict) else message
    child.stdin.write(line + "\n")
    child.stdin.flush()
    return read(child)


def initialize(directory):
    args = [BINARY, "--fixture-only", directory, "--init"]
    assert subprocess.run(args, capture_output=True, timeout=5).returncode == 0
    assert subprocess.run(args, capture_output=True, timeout=5).returncode != 0


def shutdown(child):
    if child.poll() is None:
        child.stdin.write("@quit\n")
        child.stdin.flush()
        child.wait(timeout=5)
    assert child.returncode == 0


def test_autonomy():
    with tempfile.TemporaryDirectory(prefix="fish-stage03-") as directory:
        initialize(directory)
        child = start(directory, "fixture-boot-1")
        try:
            state = read(child)
            assert all(x["latched"] for x in state["channels"])
            assert ask(child, CMDS["resume"])["accepted"]
            ask(child, "@advance 100")
            assert ask(child, CMDS["badMode"])["reasonCode"] == "INVALID_SCHEMA"
            result = ask(child, CMDS["duration"])
            subset(result, EXPECTED["durationAck"])
            assert ask(child, "@status")["channels"][1]["logicalState"] == "VIRTUAL_ON"
            assert ask(child, CMDS["duration"])["duplicate"]
            ask(child, "@network offline")
            assert ask(child, "@advance 499")["channels"][1]["logicalState"] == "VIRTUAL_ON"
            assert ask(child, "@advance 1")["channels"][1]["logicalState"] == "VIRTUAL_OFF"
            journal = ask(child, "@events")["events"]
            off = [e for e in journal if e["kind"] == "LOGICAL_OFF"]
            assert len(off) == 1
            subset(off[0], EXPECTED["autoOff"])
        finally:
            shutdown(child)
    print("PASS fixture JSON: duration, dedup, offline autonomous cutoff, durable event")


def test_kill_restart():
    with tempfile.TemporaryDirectory(prefix="fish-stage03-") as directory:
        initialize(directory)
        child = start(directory, "fixture-boot-1")
        try:
            read(child)
            assert ask(child, CMDS["resume"])["accepted"]
            ask(child, "@advance 100")
            assert ask(child, CMDS["duration"])["accepted"]
            assert ask(child, "@status")["channels"][1]["logicalState"] == "VIRTUAL_ON"
            child.kill()  # SIGKILL; no destructor/normal OFF/journal flush
            child.wait(timeout=5)
            assert child.returncode != 0
        finally:
            if child.poll() is None:
                child.kill()
                child.wait(timeout=5)
        recovered = start(directory, "fixture-boot-2")
        try:
            state = read(recovered)
            assert all(c["logicalState"] == "VIRTUAL_OFF" and c["latched"] for c in state["channels"])
            assert state["channels"][1]["reservedMs"] == 500
            journal = ask(recovered, "@events")["events"]
            assert any(e["reasonCode"] == "INTERRUPTED_UNKNOWN" and e["actualLogicalMs"] is None for e in journal)
            assert ask(recovered, CMDS["duration"])["reasonCode"] == "TOPOLOGY_MISMATCH"
            resume = dict(CMDS["resume"], bootId="fixture-boot-2", commandId="resume-2", correlationId="corr-resume-2", lockGeneration=state["channels"][1]["lockGeneration"])
            assert ask(recovered, resume)["accepted"]
            ask(recovered, "@advance 100")
            replay = dict(CMDS["duration"], bootId="fixture-boot-2", commandId="new-command", correlationId="new-corr")
            assert ask(recovered, replay)["reasonCode"] == "ALREADY_RESERVED"
            assert ask(recovered, "@status")["channels"][1]["logicalState"] == "VIRTUAL_OFF"
        finally:
            shutdown(recovered)
        # Reopening damaged state must not automatically create a fresh budget.
        path = Path(directory) / "snapshot.bin"
        payload = bytearray(path.read_bytes())
        payload[len(payload) // 2] ^= 0x5A
        path.write_bytes(payload)
        blocked = start(directory, "fixture-boot-3")
        try:
            state = read(blocked)
            assert state["storageFault"] and all(c["logicalState"] == "VIRTUAL_OFF" for c in state["channels"])
        finally:
            shutdown(blocked)
    print("PASS subprocess SIGKILL/restart: no replay, reserved budget, unknown outcome, corrupt state blocked")


if __name__ == "__main__":
    test_autonomy()
    test_kill_restart()
    print("TOTAL 2 process scenarios passed")
