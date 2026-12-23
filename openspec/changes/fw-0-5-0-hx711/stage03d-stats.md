# Stage 03d — Acquisition Hardware Tests

Diagnostic-only statistics on unique available Snapshot sequences, polled at 100 ms. Welford population variance, no sample array. Commands Sensor34 97 (120 s), 98 (status), 99 (cancel), 100 (300 s), 101 (1800 s). Phase 0 idle, 1 running, 2 complete, 3 cancelled. Start requires available snapshot and no endurance test. Other Sensor34 mutations blocked during run; WebUI calibration is not audited, do not use it. No actuator changes.

MeanMilliGrams / 1000 = mean in g; VarianceMilliGram2 / 1000 = population variance in g squared; sqrt gives standard deviation. Integer outputs truncate and saturate at type limits. Max-Min gives range; Last-First gives endpoint drift, not fitted trend. UnavailablePolls counts polls, not distinct samples. MaxAgeMs is sampled age, not continuous maximum. Count=0 means numeric statistics are placeholders. Interval spans missing sequences if any. No automatic qualification thresholds.

```mermaid
flowchart TD
 A[Snapshot] --> B{Available and new sequence?}
 B -->|Yes| C[Welford and extrema]
 B -->|No| D[Skip duplicate or count unavailable poll]
 C --> E[Report]
 D --> E
```

Run empty 120 s, loaded 300 s, then loaded 1800 s. Query 98 after each run. For repeatability and step response use separate timestamped Snapshot observations; this patch does not automate these tests. No calibration changes or real motor. Host test only; target build and OpenSpec validation pending. All hardware blockers remain.
