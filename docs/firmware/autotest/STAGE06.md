# Stage 06 — Calibration checkpoint (AT-008/016)

Read-only checkpoint, no automatic restart, tare, calibration commit or flash write. Motor disconnected. AT-005 deferred.

```mermaid
stateDiagram-v2
  [*] --> Preflight
  Preflight --> Checkpoint: safety and idle
  Checkpoint --> PASS: stable weight and unchanged configuration
  Preflight --> FAIL: unsafe or busy
  Checkpoint --> FAIL: invalid or changed
```

```mermaid
sequenceDiagram
  participant H as Host
  participant D as ESP8266
  H->>D: Sensor34 3 / safety / validation
  H->>D: Sensor34 98 / 107
  H->>D: Sensor34 102 / safety / Sensor34 3
  H->>D: Status 11
  H->>H: Save checkpoint and evidence
```

Run from fish/hil: `python -m pytest -v`, then empty platform `task smoke`, then `python runner.py calibration --confirm-disconnected --expected-grams 0 --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin`. Optional reference 350 g with `--expected-grams 350`. Do not restart or inject faults at this stage. Send ZIP. Host tests 44 PASS; hardware NOT_RUN. Comparison helper checks version and calibration fields; no CLI comparison or proof of flash durability yet. Full physical range and fault/restart verification remain open. Manual budget 5 minutes. No firmware rebuild. Existing safety and hardware blockers unchanged. Task forwarding unresolved; use direct Python. Weight failure now includes expected and actual validation data.
