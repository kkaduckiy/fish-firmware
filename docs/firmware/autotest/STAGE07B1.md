# Stage 07b.1 — Virtual Execution HIL

AT-019 / AT-020. Existing firmware diagnostic interface only; no firmware changes. Motor physically disconnected, 350 g reference, one Windows HIL runner. Operator explicitly resets diagnostic STOP in Tasmota console only after runner prompt. Runner does not allow FishFaultReset. Never use on production hardware. If connection is lost, independently restore STOP before further tests.

```mermaid
flowchart TD
 A[Windows HIL] --> B[HTTP diagnostic commands]
 B --> C[FishRegression]
 C --> D[FishVirtualPolicy]
 D --> E[Virtual execution only]
 B --> F[Sample safety and relay state]
```

```mermaid
stateDiagram-v2
 [*] --> Locked
 Locked --> Ready: operator diagnostic reset
 Ready --> Running: regression start
 Running --> Cancelled: regression stop
 Cancelled --> Running: second start
 Running --> Passed: 100 completed
 Passed --> Locked: emergency stop
 Running --> Locked: cleanup on error
```

```mermaid
sequenceDiagram
 participant O as Operator
 participant H as HIL
 participant F as Firmware
 H->>F: Verify locked and idle
 O->>F: Diagnostic reset
 H->>F: Start / duplicate start / test start
 H->>F: Cancel
 H->>F: Verify no resume after 5 s
 H->>F: Start and poll up to 720 s
 H->>F: Emergency stop and verify
```

Acceptance: duplicate starts rejected, cancellation stable, 100 completed, firmware max duration 3000–5000 ms, positive minimum heap, no observed reboot, unchanged calibration, weight 350 ±2 g, sampled physical output off, final STOP latched. Firmware internally checks each operation duration; HTTP polling is not continuous electrical measurement. No independent GPIO or power measurement. Local build hash is not device attestation. Operator prompt has no timeout. Cleanup requires working HTTP; if lost, independently restore STOP. No automatic unlock. HIL NOT_RUN. Host 93 passed. Stage 07a Windows 86 PASS and HIL smoke/guards PASS; Stage 07b WSL 87 PASS, Windows 86 PASS/1 skipped. Raw user archives not verified. AT-005 deferred; all hardware blockers remain. OpenSpec strict validation not run.
