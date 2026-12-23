# Stage 04c — Stability Detection

Three consecutive distinct valid signed weight samples, span <= 2 g. Duplicate sequence ignored; sequence gaps and invalidation reset the window. Poll every 100 ms. Sensor34 102 also refreshes the policy using the current snapshot. StabilityChecked indicates a complete valid window; Stable is independent of Valid. StableSamples and SpanGrams expose window diagnostics. No motor integration or flash writes. Threshold provisional; ADC saturation and hardware qualification remain open.

```mermaid
flowchart TD
 A[Valid snapshot] --> B{Valid?}
 B -->|No| C[Reset window]
 B -->|Yes| D[Distinct consecutive sequence]
 D --> E[Three sample window]
 E --> F{Span <= 2 g?}
 F -->|Yes| G[Stable]
 F -->|No| H[Unstable]
```

Hardware: verify 350 g and zero plateaus, changing load, fault injection and recovery. Do not connect motor. Formal tasks closure pending.
