# Stage 06c — Calibration Fault Recovery

AT-008 / AT-016: программная инъекция HX711, без изменения прошивки. Двигатель физически отключён, груз 350 г, других испытаний нет. CAL-P02: PASS по отчёту оператора, uptime 14009 → 33, семь параметров совпали; причина перезапуска и физическая безопасность независимо не подтверждены.

```mermaid
flowchart TD
 A[Runner: lock + safety] --> B[Checkpoint BEFORE]
 B --> C[Sensor34 91: one injection]
 C --> D[90 / 102 / safety / uptime]
 D --> E{Recovered?}
 E -->|No, within 60s| D
 E -->|Yes| F[Checkpoint AFTER + compare]
 E -->|Timeout| G[FAIL]
 F --> H[JSON / JUnit / Allure]
```

```mermaid
sequenceDiagram
 participant R as Runner
 participant H as HX711 firmware
 R->>H: checkpoint, 90
 R->>H: Sensor34 91
 loop Poll ~1s plus HTTP latency
 R->>H: 90, 102, safety, uptime
 H-->>R: unavailable then recovered
 end
 Note over H: Native injection expires at 20s
 R->>H: checkpoint, weight 350 ±2g
```

Acceptance: observed unavailable and invalid during injection; timeout/init counters increase; no observed reboot; stable 350 ±2 g; all seven calibration fields unchanged; sampled safety passes. Host deadline 60s checked between polls, not a hard transport deadline. No automatic retry or early clear; after interruption verify native fault expired. Local lock only. Physical failure and power cycle not tested. No production acceptance.

PowerShell from fish/hil: `python -m pytest -v`, then with empty platform `task smoke`, install 350 g and run `python runner.py fault-recovery --confirm-disconnected --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin`. Manual time ~5 min. Send run ZIP. `python compare_checkpoints.py --list artifacts` lists valid snapshots. Existing output reports are never overwritten.
