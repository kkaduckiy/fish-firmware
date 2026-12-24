# Stage 05e — Calibration persistence

05d hardware smoke accepted: zero -84516, reference 55780 at 350 g, candidate 400/-211/-84400; cancellation retained Ref50. OpenSpec 13/13. CAL-09: read-only Sensor34 3 blocked during session.

112 requires exact command, Ready, available stable ADC, POWER1 off, no statistics/endurance, standard conversion, unchanged precision/max and revalidated candidate. Updates reference, factor, tare, offset and runtime, invalidates windows and requests SettingsSave(0). Completed means applied and save requested, not verified durable storage. Native SettingsSave is void; ESP8266 flash erase/write results are not propagated. No atomic power-loss guarantee. CAL-09 allows exact read-only 3; mutations remain blocked.

```mermaid
flowchart TD
 A[112] --> B{Ready and valid?}
 B -->|No| C[Reject]
 B -->|Yes| D[Apply RAM and runtime]
 D --> E[Invalidate windows]
 E --> F[Native SettingsSave 0]
 F --> G[Verify after restart]
```

Host: 16 HX suites passed with UBSan; target build, strict validation and hardware persistence pending. AT-008/016 open; power interruption and repeated writes deferred. No physical motor. Existing blockers retained. Configuration comparison covers precision/max, not arbitrary external settings changes. No flash readback. Session completion is set before native save; no durable acknowledgement.
