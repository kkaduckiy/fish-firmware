# Stage 02a — HX711 startup recovery

ESP8266 Fish GPIO HX711 only. Start when uptime >= 2, poll every 100 ms without readiness wait, retry after 5 s if no readiness within 1 s or allocation fails. No second GPIO owner. Native initialization is invoked only when DAT is low; readiness is checked again without waiting. The native discarded first read is omitted for Fish. On retry suppress implicit tare; explicit calibration commands remain unchanged. A zero stored offset is not evidence of valid calibration. No claim of valid weight or safety qualification. Runtime reads still use native blocking HxRead; disconnect recovery and stale data handling are not implemented here. Non-Fish builds retain original path. Fish M5 I2C scale is outside scope. No motor actuation. All blockers remain open.

```mermaid
stateDiagram-v2
  [*] --> Waiting: uptime >= 2
  Waiting --> Initialized: DAT low and init success
  Waiting --> Retry: timeout or init failure
  Retry --> Waiting: 5 seconds
```

Host policy test: initial success, timeout, repeated failure, retry timing, terminal state, millis wrap. Target build and hardware tests pending. Thresholds provisional; no hardware fault injection until a safe bench procedure is agreed.
