# Stage 06b — Calibration Persistence Regression (docs.14)

AT-008/016: offline comparison of successful checkpoints. Stage06 Windows 44/44 and 0/350 g HIL PASS. AT-005 deferred. No device commands added, no firmware change. CAL-P01 implemented; CAL-P02/03 require operator-controlled restart/power cycle and new evidence; CAL-P04/05 fault recovery and CAL-P06 independent safety remain pending.

```mermaid
flowchart TD
 A[Before run] --> V[Validate PASS and schema]
 B[After run] --> V
 V --> C[Compare seven fields and version/build hash]
 C --> D{Load or restart criteria}
 D -->|match| P[PASS JSON]
 D -->|mismatch| F[FAIL JSON]
```

```mermaid
sequenceDiagram
 participant O as Operator
 participant R as Existing runner
 participant C as Offline comparator
 O->>R: Checkpoint before
 O->>O: Controlled restart, motor disconnected
 O->>R: Checkpoint after, same load
 O->>C: Two run directories
 C-->>O: JSON and exit code
```

State: NOT_RUN -> VALIDATING -> PASS/FAIL. Restart comparison requires lower uptime and same load; load comparison requires 0/350 g and nondecreasing uptime. Neither proves restart cause or uninterrupted safety. Local build hash is not device attestation. Output is exclusive-create to avoid overwriting evidence. No JUnit/Allure for offline comparator yet.

Manual test <=10 min: apply patch, pytest (53 expected), compare existing runs with command in delivery. For restart use new before/after checkpoints at 0 g, with physical motor disconnected and no active tests; operator initiates restart only after checking safe state. If device fails to recover, stop and retain evidence. Do not tare or modify calibration. Full range and independent GPIO2/STOP hardware blockers remain. PRODUCTION NO-GO.
