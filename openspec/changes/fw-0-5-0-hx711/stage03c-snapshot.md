# Stage 03c — Weight Snapshot

Diagnostic acquisition interface, not a safety qualification. Sensor34 96 is read-only. Available distinguishes zero from unavailable; unavailable numeric values are placeholders. Raw is precision-scaled filtered absolute ADC (AbsRaw). TimestampMs is monotonic uptime, Sequence increments per normal completed window, survives sensor reinitialization but not reboot. AgeMs is UINT32_MAX before a usable window or after invalidation; age >= 2000 ms is unavailable. Fixed tare and standard conversion required. Alternative absolute conversion deliberately unsupported. No actuator integration.

```mermaid
flowchart TD
 A[HX711] --> B[Ten samples] --> C[Trimmed mean] --> D[Weight conversion] --> E[Snapshot] --> F[Sensor34 96]
 E -. future .-> G[Supervisor]
```

Host policy test covers zero, unavailable, expiry, invalidation, sequence and millis wrap. Target build and hardware acceptance pending. All hardware blockers remain. Calibration WebUI paths require separate audit in Stage 05. No physical motor.

## Hardware check
After flashing query `Sensor34 96` twice, remove and restore load, check zero is available, inject with `Sensor34 91`, query 96 during fault and after 30 seconds. Verify sequence advances after recovery, calibration unchanged, POWER1 OFF and POWER2 ON. No full endurance run required yet.
