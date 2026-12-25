# Stage 07c — Restart During RUNNING (AT-006)

## Scope
Host-only runner change; no firmware or safety-policy changes. Motor physically disconnected, 350 g reference, uptime >=120 s, exclusive Windows HIL session. Operator performs existing diagnostic reset and software restart in Tasmota console. Neither command is added to the HTTP allowlist. Observe active virtual output and regression RUNNING before requesting restart. Operator must attest within 30 s. Verify uptime decreases and is consistent with the restart window. Observe IDLE, zero completed operations, STOP, physical output disabled and relay state for 60 s; verify locked start rejection, version, calibration and weight. Always attempt emergency STOP and verify cleanup.

```mermaid
stateDiagram-v2
  [*] --> LOCKED
  LOCKED --> RUNNING: operator diagnostic reset / regression start
  RUNNING --> REBOOT: operator restart
  REBOOT --> OBSERVE: uptime decrease
  OBSERVE --> PASS: 60s idle and locked
  OBSERVE --> FAIL: invariant violation
  RUNNING --> FAIL: timeout or cancellation
  PASS --> LOCKED: cleanup
  FAIL --> LOCKED: attempt cleanup
```

```mermaid
sequenceDiagram
  participant H as HIL
  participant O as Operator
  participant E as ESP8266
  H->>E: preflight and baseline
  O->>E: diagnostic reset
  H->>E: virtual regression start
  E-->>H: RUNNING / VirtualOn
  O->>E: Restart 1
  H->>E: uptime / safety / idle polling
  loop 60 seconds
    H->>E: safety and lifecycle
  end
  H->>E: locked start rejection and calibration
  H->>E: EmergencyStop
```

## Evidence and limits
restart-before.json, restart-recovery.json, events.jsonl, result.json, JUnit and Allure. Host mocks do not prove physical restart or GPIO behavior. RUNNING is sampled before operator action, not at exact reset instant; the 30 s window bounds but does not eliminate this uncertainty. HTTP failures may prevent cleanup; keep motor disconnected and restore STOP manually if needed. No independent boot pulse measurement. HIL NOT_RUN; AT-006 remains open. Manual preparation and action under 5 min; automated observation 60 s, recovery timeout 120 s excluding request latency. AT-005 deferred; all hardware blockers retained.

## Prior evidence
Stage 07b.1 PASS per console and prior archive review; two FAIL attempts retained, operator error per user. Stage 07b WSL 87/87 PASS. Production NO-GO.
