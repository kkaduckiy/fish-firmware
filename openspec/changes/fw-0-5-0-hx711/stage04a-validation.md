# Stage 04a - Weight Validation Contract

Stage 03d: A/B/E pass; C accepted with operator-confirmed platform contact; D partial, remaining qualification deferred to Stage 08. No production qualification.

Sensor34 102 is read-only and available during diagnostic runs and HX711 offline. Reason 0 OK, 1 unavailable (including invalidated snapshot), 2 stale (known age >= 2000 ms). Unknown age UINT32_MAX maps to unavailable. Valid means freshness and availability only; RangeChecked and StabilityChecked remain zero. Invalid weight is a placeholder, not a measured zero. No persistent state, no actuator integration, no calibration change. Native negative clamping remains unresolved. All hardware blockers retained.

```mermaid
flowchart TD
 A[Snapshot] --> B{Known age?}
 B -->|No| C[Unavailable]
 B -->|Yes| D{Age >= 2000 ms?}
 D -->|Yes| E[Stale]
 D -->|No| F{Available?}
 F -->|No| C
 F -->|Yes| G[Valid freshness only]
```

Host tests cover initial, wrap, age boundary, unavailable, invalidation, recovery and inconsistent input. Target build and hardware verification pending. OpenSpec tasks not closed.
