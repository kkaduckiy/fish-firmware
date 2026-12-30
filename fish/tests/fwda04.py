"""Software-only Firmware safety regression and synthetic wall-clock soak."""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import tempfile
import time
from pathlib import Path

from fwd03_lifecycle import Metadata, Publisher

REPO = Path(__file__).resolve().parents[2]
PHASES = (("baseline", 1800, 0), ("burst", 300, 10), ("soak", 86400, 1))


def host_regression():
    compiler = shutil.which("g++")
    if compiler is None:
        raise SystemExit("BLOCKED: g++ unavailable")
    sources = sorted((REPO / "fish/tests").glob("*_test.cpp"))
    print(subprocess.check_output([compiler, "--version"], text=True).splitlines()[0], flush=True)
    fd, binary = tempfile.mkstemp(prefix="fwda04-")
    os.close(fd)
    try:
        for source in sources:
            subprocess.run([compiler, "-std=c++11", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-fsanitize=undefined",
                            "-fno-sanitize-recover=undefined", str(source), "-o", binary],
                           check=True, cwd=REPO, timeout=60)
            subprocess.run([binary], check=True, cwd=REPO, timeout=20)
            print("PASS", source.name, flush=True)
    finally:
        Path(binary).unlink(missing_ok=True)
    print("host_programs", len(sources))


def synthetic_phases(phases):
    metadata = Metadata("TTGO_T12", (("STATE", 60), ("SENSOR", 120)), 1)
    publisher = Publisher("2" * 32)
    session, samples = 100, {}
    offers = {"READY": 0, "CHANGE": 0}
    last_max_latency_ns = 0

    def transport(report):
        if report.retained or report.qos != 0:
            raise RuntimeError("Discovery profile invariant")
        offers[report.cause] += 1
        return True

    for name, duration, events_per_second in phases:
        phase_begin = time.monotonic()
        deadline = phase_begin + duration
        tick = phase_begin
        cycles = 0
        reconnects = 0
        while time.monotonic() < deadline:
            now = time.monotonic()
            begin = time.perf_counter_ns()
            if events_per_second:
                if cycles % (events_per_second * 60) == 0:
                    publisher.disconnect()
                    session += 1
                    if not publisher.ready(f"{session:032x}", now, metadata):
                        raise RuntimeError("Session did not open")
                    reconnects += 1
                publisher.changed(now, metadata)
                publisher.step(now, transport)
            last_max_latency_ns = max(last_max_latency_ns, time.perf_counter_ns() - begin)
            cycles += 1
            tick += 1 / max(events_per_second, 1)
            time.sleep(max(0, min(tick, deadline) - time.monotonic()))
        ended = time.monotonic()
        if ended - phase_begin < duration:
            raise RuntimeError("Incomplete real time phase")
        samples[name] = {"seconds": ended-phase_begin, "cycles": cycles, "reconnects": reconnects}
        print(name, json.dumps(samples[name]), flush=True)
    print(json.dumps({"evidence":"synthetic-model-only", "phases": samples,
                      "offers":offers, "max_model_tick_ns":last_max_latency_ns}))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--software-only", action="store_true", required=True)
    modes = parser.add_mutually_exclusive_group(required=True)
    modes.add_argument("--dry-run", action="store_true")
    modes.add_argument("--host", action="store_true")
    modes.add_argument("--synthetic-smoke", action="store_true")
    modes.add_argument("--synthetic-soak", action="store_true")
    args = parser.parse_args()
    manifest = REPO.parent / "release/G1-manifest.json"
    if hashlib.sha256(manifest.read_bytes()).hexdigest() != "7d0629b9f21ead4f307f4f16822c2e861c1720d28540c861013e2014bd697d96":
        raise SystemExit("BLOCKED: incorrect G1 manifest")
    print("head", subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=REPO, text=True).strip())
    print("target build, actual Native soak, and HIL: BLOCKED", flush=True)
    if args.dry_run:
        print(json.dumps({"planned_synthetic_phases":PHASES,"executed":False}))
    elif args.host:
        host_regression()
    elif args.synthetic_smoke:
        synthetic_phases((("smoke-baseline",2,0),("smoke-burst",2,10),("smoke-soak",2,1)))
    else:
        try:
            synthetic_phases(PHASES)
        except KeyboardInterrupt:
            raise SystemExit("INTERRUPTED: no completed soak evidence")


if __name__ == "__main__":
    main()
