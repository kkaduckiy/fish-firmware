# Stage 06d — Power Cycle Persistence

AT-008 / CAL-P03. Read-only HIL runner, no firmware change. Stage 06c operator host 59/59 and HIL PASS. Physical motor disconnected; no concurrent test. Empty platform, uptime >=120 s. Disconnect only low-voltage controller supply, including any USB backfeed. Do not touch mains wiring.

## Architecture / state
```mermaid
stateDiagram-v2
 [*] --> Preflight
 Preflight --> Before
 Before --> OffAttestation
 OffAttestation --> OfflineProbe
 OfflineProbe --> OnAttestation
 OnAttestation --> Recovery
 Recovery --> Compare
 Compare --> PASS
```
Any failed assertion terminates with FAIL; Ctrl+C yields CANCELLED. Local device lock held across operator prompts.

## Timing
```mermaid
sequenceDiagram
 participant H as HIL
 participant O as Operator
 participant E as ESP8266
 H->>E: Read calibration, safety, weight
 H->>O: Disconnect low-voltage supply; type OFF
 O-->>H: OFF
 H->>E: FishVersion (expected transport failure)
 Note over H: Wait 5 seconds
 H->>O: Restore supply; type ON
 O-->>H: ON
 loop Up to 120s polling window
 H->>E: FishVersion, safety, weight
 end
 H->>E: Read calibration and uptime
 H->>H: Compare, JSON/JUnit/Allure/ZIP
```

## Run (PowerShell)
```powershell
cd D:\esp\Tasmota
git apply --check ..\fish-autotest-stage06d.patch
if ($LASTEXITCODE -eq 0) { git apply ..\fish-autotest-stage06d.patch }
cd fish\hil
python -m pytest -v
task smoke
python runner.py power-cycle --confirm-disconnected --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin
```
At OFF prompt disconnect power, then type OFF. At ON prompt restore power, then type ON. Send ZIP even on FAIL. If interrupted restore supply safely and inspect controller; no automatic switching. Manual target <=5 min; prompts have no automatic timeout. HTTP requests may extend 120s polling window. Offline probe is transport/JSON failure, not independent electrical evidence. Uptime decrease, same calibration and weight, sampled safety required. Build hash identifies local binary only. HW-07 and other blockers unchanged; production NO-GO. Host 66 tests; hardware NOT_RUN.
