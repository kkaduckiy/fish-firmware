# Stage 02c — controlled fault injection

Boot 57 normal regression passed: 491 s, 0/249/350 g, Cal 400, Tare -211, final heap 14312. Sensor34 90 queries diagnostic status, 91 injects readiness failure for at most 20 seconds, 92 clears it. Commands are handled even without Hx. Injection requires a ready window, fixed tare and no active calibration/tare. Counters are volatile. WindowReady is not a full freshness contract. No motor actuation changes. Physical faults and calibration transaction recovery remain open.

```mermaid
stateDiagram-v2
  Ready --> Injected: Sensor34 91
  Injected --> Retry: runtime timeout
  Retry --> Retry: readiness denied
  Retry --> Acquiring: injection expires or 92
  Acquiring --> Ready: new window
```

Host policy tests only; target build and hardware recovery pending. Do not use calibration UI during testing. All hardware blockers retained.
