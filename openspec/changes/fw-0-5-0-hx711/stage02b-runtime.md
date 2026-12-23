# Stage 02b — Runtime Recovery

Boot 55/56 confirmed normal startup, 350/349 g, Cal 400, Tare -211. Runtime GPIO read uses zero readiness wait and an out-of-range signed 32-bit sentinel, preserving legitimate ADC -1. After 2000 ms without a successful read and a failed poll, release driver state and enter existing 5000 ms startup retry. Recovery uses saved settings and suppresses implicit tare. Suppress HX711 display until a new 10-sample window. Legacy HxWeight returns zero if unavailable; it is NOT a validity contract. Full window freshness, calibration transaction recovery and electrical fault detection remain open. No motor actuation. All blockers retained.

```mermaid
stateDiagram-v2
  [*] --> Acquiring
  Acquiring --> Publishing: ten samples
  Publishing --> Retry: failed poll and 2 s without sample
  Acquiring --> Retry: failed poll and 2 s without sample
  Retry --> Acquiring: startup success after retry
```

Host policy tests pass (startup and runtime, 8 bytes each). Target compilation, fault injection, repeated recovery heap checks and OpenSpec CLI validation pending. No hot unplug procedure approved. Do not calibrate during fault tests. Existing M5 I2C path outside Fish GPIO scope.
