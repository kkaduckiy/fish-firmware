# Stage 07b — Virtual Execution Regression (host)

AT-019 / AT-020: actual firmware headers compiled on host. No firmware changes, HTTP commands, GPIO or device STOP reset. Stage 07a HIL evidence pending. Smoke remains 350 g. AT-005 deferred.

```mermaid
flowchart LR
 A[pytest] --> B[g++ actual firmware headers] --> C[Virtual policy and regression] --> D[Assertions]
```

```mermaid
stateDiagram-v2
 [*] --> IDLE
 IDLE --> RUNNING: healthy isolated fixture
 RUNNING --> PASS: 100 completed
 RUNNING --> CANCELLED: cancel
 RUNNING --> FAIL: unhealthy
```

```mermaid
sequenceDiagram
 participant T as Host clock
 participant P as Virtual policy
 participant R as Regression
 T->>R: start 0 ms
 loop 100 operations
 T->>P: tick each 1000 ms
 T->>R: tick after policy
 Note over P,R: 3000 ms execution + 1000 ms gap
 end
 R-->>T: PASS, completed 100
```

Tests: locked start rejection, 100 operations, concurrent start rejection, cancellation and no continuation, unhealthy transition. 87 pytest passed on Linux with g++; Windows requires g++ on PATH or CXX executable. Missing compiler is SKIP, not PASS. No physical test performed. Stage 07b HIL remains NOT_RUN; unlocking device STOP deferred until Stage 07a evidence and explicit safe fixture review. All hardware blockers retained. No OpenSpec strict validation. Manual check under 5 minutes if compiler already installed.

Run `python -m pytest -v` from fish/hil. No flashing. No hardware commands. Preserve logs. Next: device virtual execution with explicit safe preconditions, then restart during RUNNING.
