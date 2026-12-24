# Stage 05d — diagnostic calibration capture

Implemented on supplied Stage05c archive. No commit command, no writes of candidate settings. Raw stream is independent of calibrated weight eligibility; native startup and auto-tare behavior remain unchanged. Three filtered windows, maximum span 800 scaled counts, freshness <2000 ms. Combined snapshot/stability object 24 bytes on host; session 36 bytes. Threshold preliminary.

```mermaid
flowchart TD
 ADC --> Filter --> RawSnapshot --> Session --> Candidate
 Filter --> NativeWeight --> Telemetry
 Candidate -. future 05e .-> Settings
```

```mermaid
stateDiagram-v2
 Idle --> WaitZero: 106 mass
 WaitZero --> WaitReference: 108
 WaitReference --> Ready: 109
 Ready --> Cancelled: 110
 WaitZero --> Failed: timeout or loss
 WaitReference --> Failed: timeout or loss
 Ready --> Failed: timeout or loss
```

107/111 status, 110 cancel. 112 not implemented. Active session blocks other sensor commands except 90/96/102 and blocks HX WebUI. Fault injection 91 is blocked during session; physical loss HIL deferred. Safety check is POWER1 logical off only; not a hardware safety qualification or cross-supervisor interlock. Existing native auto-tare and legacy calibration outside session not fixed. Command parser and full driver not target-built; host tests exercise isolated raw stream and session, not Tasmota dispatcher. No motor connected. All blockers remain.

Smoke <= 7 minutes: record Sensor34 3, FishSafetyStatus, Power1; unload platform, start Sensor34 106 350, wait 5 seconds, query 107 and capture 108; load 350g, wait 5 seconds, query 107 and capture 109; inspect 111, cancel 110, verify Sensor34 3 unchanged. Stop if any unexpected state. Phase 1/2/3/6 respectively. AT-008/016 remain open; AT-001 remains deferred. Target build and strict OpenSpec pending.
