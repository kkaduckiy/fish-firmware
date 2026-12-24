# AT-004 — Stability 30 min

База: docs.10 и Autotest Stage03. Прошивка не изменяется. Двигатель физически отключён. Ручное участие 7 минут, автоматическое испытание 30 минут. Сначала smoke без груза, затем установить 350 г и дождаться стабильности. Запуск из fish/hil: `task stability -- --confirm-disconnected --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin`.

```mermaid
stateDiagram-v2
  [*] --> Preflight
  Preflight --> Running: Sensor34 101
  Running --> Running: Sensor34 98 / 96 / safety / uptime
  Running --> Complete: Phase 2
  Running --> Cancel: error or interruption / Sensor34 99
  Complete --> Evidence
  Cancel --> Evidence
```

```mermaid
sequenceDiagram
  participant H as HIL
  participant F as Firmware
  H->>F: 101 start
  loop 30 minutes
    F->>F: native stats every 100 ms
    H->>F: 98, 96, safety, heap, uptime
    F-->>H: JSON
  end
  H->>F: 3 calibration and 102 weight
  H->>H: CSV, JSON, JUnit, Allure, ZIP
```

Native stats are authoritative for unavailable and age. HTTP samples are not exhaustive. Weight baseline and final 348–352 g; native min/max/variance recorded without new acceptance thresholds. Calibration read and validation 102 are blocked while native stats active; do not query during run. Timeout 1860 s; cancellation best effort, inspect device if not confirmed. Local lock only. Build hash is operator-supplied local file, not attestation. HTML graph rendering, commit identity, serial evidence and strict OpenSpec validation pending. Host 31 tests PASS; actual HIL NOT_RUN. No hardware blocker closed.
