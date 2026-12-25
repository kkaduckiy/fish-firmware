# Stage 07a — Locked lifecycle guards

Baseline: Stage 06d; CAL-P03 PASS per operator console, raw archive pending. AT-005 deferred. No firmware changes.

## Architecture
```mermaid
flowchart LR
 H[HIL Runner] -->|HTTP allowlist| F[Fish supervisor]
 F --> L[STOP latch]
 L --> V[Virtual policy: reject]
 F --> E[Evidence JSON / JUnit / Allure]
```
## State transitions
```mermaid
stateDiagram-v2
 [*] --> Preflight
 Preflight --> Locked: safety and idle
 Locked --> Locked: TestStart rejected
 Locked --> Locked: RegressionStart rejected
 Locked --> Verified: EmergencyStop and idle confirmed
 Locked --> Failed: unexpected response
```
## Sequence
```mermaid
sequenceDiagram
 participant H as HIL
 participant F as ESP8266
 H->>F: Safety / Status / RegressionStatus
 H->>F: FishTestStart
 F-->>H: false
 H->>F: Safety / Status
 H->>F: FishRegressionStart
 F-->>H: false
 H->>F: Safety / Status
 H->>F: FishEmergencyStop
 F-->>H: true
 H->>F: Safety / Status
```
## Acceptance
Motor physically disconnected; 350 g reference; no other active tests. STOP remains latched. POWER1 OFF, POWER2 ON; virtual output false; both starts rejected. No FaultReset, Restart or destructive commands. Cleanup is best effort if transport fails; inspect device before further tests. No continuous GPIO evidence. AT-006/019/020 full acceptance pending. Host 86 tests passed; HIL NOT_RUN.

## Windows
Apply patch with git apply --check then git apply. Run python -m pytest -v; task smoke (350 g); python runner.py smoke --expected-grams 0 optional with empty platform. Restore 350 g before python runner.py lifecycle-guards --confirm-disconnected --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin. Manual budget 5 minutes. No flash. Save ZIP even on failure. All hardware blockers retained. PRODUCTION NO-GO.
