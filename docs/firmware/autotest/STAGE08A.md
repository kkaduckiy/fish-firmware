# Stage 08a — Network baseline

Read-only HIL observation: three samples, five seconds between samples. No configuration writes, no STOP reset. Weight is not a prerequisite for this network-only mode. The existing Smoke remains 350 g.

```mermaid
flowchart TD
 A[HTTP authentication check] --> B[Version and STOP checks]
 B --> C[Status 11 projected metrics and FishMemory]
 C --> D{Three valid samples?}
 D -->|No| E[FAIL evidence]
 D -->|Yes| F[Final STOP check and PASS evidence]
```

```mermaid
sequenceDiagram
 participant R as Runner
 participant E as ESP8266
 loop Three samples, 5 s spacing
 R->>E: FishSafetyStatus / Power1 / Power2
 R->>E: Status 11 / FishMemory
 E-->>R: Counters, RSSI, time, heap
 end
 R->>E: Final safety check
```

Acceptance: positive MQTT and Wi-Fi historical counters, unchanged counters during observation, nondecreasing uptime, RSSI 0–100, positive heap, parseable device time, STOP active and expected outputs. No RSSI or heap quality threshold agreed. Status 11 evidence is projected to omit SSID/BSSID. HTTP authentication negative check retained. MQTT live connection, TLS peer validation, DNS resolution, NTP synchronization and ACL remain NOT_VERIFIED; historical counters are not proof of connectivity. Local binary hash is not remote attestation. No continuous GPIO measurement.

Stage 07c HIL PASS accepted from prior evidence review; AT-006 implemented scenario passed. AT-005 deferred; all hardware blockers remain. AT-007/012/017 not closed. Host tests 108 passed; HIL NOT_RUN.

PowerShell: `python runner.py network-baseline --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin` from fish/hil. No Tasmota console commands. Expected PASS in approximately 15–30 seconds. On FAIL retain archive; no configuration changes.
