# Stage 05c — Calibration State Machine

Standalone C++11 session, 36 bytes on host, compile-time budget 40 bytes. No Settings, GPIO, flash or driver integration. Explicit capture requires available stable sample and sequence different from previous capture/start. Caller must supply fresh raw ADC stability, not gram stability, and enforce actuator interlocks and exclusive access. Each phase has provisional 60 s timeout, unsigned elapsed time; tick must run periodically. Failure or cancellation discards candidate. Candidate is readable only in Ready. Commit acknowledgement does not persist anything; integration must validate interlocks and commit synchronously before acknowledgement. No physical zero/reference verification yet.

```mermaid
stateDiagram-v2
 Idle --> WaitZero: start
 WaitZero --> WaitReference: explicit stable capture
 WaitReference --> Ready: valid reference capture
 Ready --> Completed: commit acknowledgement
 WaitZero --> Failed: timeout/loss/unsafe/invalid raw
 WaitReference --> Failed: timeout/loss/unsafe/calculation
 Ready --> Failed: timeout/loss/unsafe
 WaitZero --> Cancelled: cancel
 WaitReference --> Cancelled: cancel
 Ready --> Cancelled: cancel
```

```mermaid
sequenceDiagram
 participant Operator
 participant Session
 participant Arithmetic
 Operator->>Session: start
 Operator->>Session: capture zero (fresh stable raw)
 Operator->>Session: capture reference (fresh stable raw)
 Session->>Arithmetic: calculate
 Arithmetic-->>Session: candidate or error
 Operator->>Session: read candidate
 Note over Operator,Session: Persistence integration deferred to 05e
```

Host C++11 UBSan: session and arithmetic suites PASS. No target build, OpenSpec strict or HIL run. AT-008/016 remain open. 04d-fix01 hardware smoke pending; all blockers unchanged. Next 05d raw capture and driver integration. Manual test duration zero for this isolated stage.
