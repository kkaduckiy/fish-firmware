# Autotest Stage 05 — AT-005 Heap Soak

Apply only after AT-004 finishes. No firmware changes. Motor physically disconnected, empty platform, stable zero. Keep Windows awake and network available for 24h. Do not run concurrent tests.

```mermaid
flowchart TD
 A[Preflight and local lock] --> B[Read-only polling]
 B --> C{24 hours elapsed?}
 C -->|No| B
 C -->|Yes| D[Compare calibration and heap medians]
 D --> E[Evidence ZIP]
 B -->|Error or cancellation| E
```

Poll safety, relay states, heap, uptime, MQTT and Wi-Fi counters, then sleep 30s. Uptime regression or lag >10s fails. Transport failure fails without retry. Reconnect counts are recorded, not acceptance thresholds. Compare first and last 10% sample medians; proposed maximum decline 512 bytes, not yet agreed. This metric does not prove absence of leaks. No continuous GPIO observation. No writes or fault injection. Existing local lock only. Build hash identifies supplied local binary, not device attestation.

```powershell
cd D:\esp\Tasmota
 git apply --check ..\fish-autotest-stage05.patch
 if ($LASTEXITCODE -eq 0) { git apply ..\fish-autotest-stage05.patch }
cd fish\hil
.\.venv\Scripts\Activate.ps1
python -m pytest -v
task smoke
# Only after agreeing the proposed 512-byte threshold:
python runner.py soak --confirm-disconnected --max-drop-bytes 512 --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin
```

Manual time ~7 min; automatic 24h. Send ZIP. Ctrl+C cancels, no device state to undo. CSV is flushed each poll; abrupt host termination may leave no final ZIP. Host tests 38 passed, simulated time only. HIL NOT_RUN; OpenSpec validation pending. All hardware blockers retained.
