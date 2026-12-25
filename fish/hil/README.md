# Fish HIL v0.1.0 — Stage 01
Python 3.10+, standard library runtime. Run from fish/hil: `python runner.py smoke`; with motor physically disconnected and 350 g reference load: `python runner.py regression --confirm-disconnected`. Copy .env.example to .env beside runner.py and set FISH_DEVICE_PASSWORD. Values are literal, without quotes; no interactive prompt. Never commit .env. HTTP only on isolated LAN; no proxy. Do not share raw reports outside trusted environment (network identifiers). No relay writes. Do not run concurrent operators/runners. On transport failure inspect device; cancellation is best effort. JSONL and result JSON archived automatically. pytest optional for host tests. Allure, CSV, MQTT and wrong-password negative test deferred. Hardware acceptance pending. Version 0.4.0 accepted provisionally based on observed API; not proof of fix installation.

```mermaid
flowchart LR
  Runner -->|Authenticated HTTP| Tasmota --> HX711
  Runner --> JSONL --> ZIP
```
```mermaid
stateDiagram-v2
  [*] --> Smoke
  Smoke --> Regression: explicit confirmation
  Regression --> Pass: 100 cycles
  Regression --> Fail: error or timeout
  Fail --> Cancel: best effort
```
```mermaid
sequenceDiagram
  Runner->>Tasmota: Sensor34 103
  loop every 5 seconds
    Runner->>Tasmota: Sensor34 104 / safety / diagnostics
    Tasmota-->>Runner: JSON
  end
```

# Autotest synchronization — Stage 02
Baseline: source archive FW0.5.0 and docs.8. No firmware changes.
Apply patch with git apply --check, then git apply. Run openspec validate --all --strict.
From fish/hil with existing .venv and .env:
```powershell
python -m pytest -v
python runner.py smoke
python runner.py regression --confirm-disconnected --stress --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin
```
Motor physically disconnected; 350 g reference; no parallel operators. Manual participation estimated 8 minutes; automated regression up to 70 minutes. Send artifacts ZIP. Local lock only; stale lock must be removed only after verifying no owner and no active run. HTTP on isolated network only. Do not send .env.


## Autotest synchronization / docs.9
AT-001/002/003/010 IMPLEMENTING. Source archive contains baseline HIL with .env; previous extended runner absent. Historical 04d-fix01 100/100 reported in prior review; not current build acceptance. New host run: 13 Python tests PASS; C++ boundary test UBSan PASS (251 delays, wrap, repeated reads, manual expiry). HIL current build NOT_RUN. Stress polling 250 ms pause, local lock, JUnit/Allure JSON and optional local build SHA-256 implemented. Exact phase/boundary coverage, serial raw logs, commit identity, cancellation verification and Allure rendering pending. All hardware blockers unchanged.

Smoke: empty platform, stable 0–2 g. Regression: 350 g reference. Do not tare automatically.

AT-004: see docs/firmware/autotest/STAGE04.md. Run task stability -- --confirm-disconnected with 350 g and motor disconnected.

Stage 07a: task smoke uses 350 g. Empty platform: python runner.py smoke --expected-grams 0. Locked guards: python runner.py lifecycle-guards --confirm-disconnected --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin
