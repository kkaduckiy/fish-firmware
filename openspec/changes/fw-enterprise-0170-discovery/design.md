# Design — Fish Firmware for Enterprise 0.17.0

## Invariants and ownership

Enterprise owns candidate registry, identity proof, modes/RBAC, source binding, batch/manual/trusted auto, mapping and audit. Firmware only emits agreed metadata. Legacy approved route passive observation unchanged; no active Status or onboarding command. FWC 0.16 exact telemetry/config/receipt semantics, safety/independent STOP/acquisition/OLED/relay/local plan ≤24h, profile admission, previous test evidence and HW blockers unchanged. No version bump or physical action from this delta.

## Design decisions

1. Audit actual stable ID and storage first. Reuse approved durable ID or controlled one-time opaque ID generation/provisioning with atomic versioned record and integrity. Stable normal reboot/reconnect/IP/OTA; explicit reset/generation/replacement review, no new trusted ID on corrupt store. Separate stable ID, identity generation, config revision and volatile boot/session/seq, no flash write per announcement. Old records recover or unknown; preserve calibration/safety/plan/other config. Actual LittleFS/settings layout and migration/rollback after dependency audit, no speculative partitions.
2. Produce snapshot of allowed model/build/schema, declared logical roles/channels/sensors/display, period/groups and quality/revision. Bound memory and schema, unknown explicit, no secrets. TTGO POWER2 OLED not second feeder; Sonoff single controller/four channels only with confirmed actual profile, no safety/physical proof. Exact native topic/fields version jointly agreed, existing contract reused where compatible. Native unknown no manufacture capability; legacy not forced to upgrade.
3. Hook existing MQTT ready state + meaningful committed config changes; recompute bounded current report after connection, coalesce changes, no stale offline replay, non-retained agreed delivery, bounded retry/backoff, optional approved heartbeat off default. Keep normal telemetry T, server S and retention independent. No PUBACK/report as ACK/PERSISTED or registration proof. Existing FWC path untouched. No new subscriptions/control/config commands.
4. Trust remains server-side: exclusive verified route/principal or separately approved native enrollment proof, fresh session verified. Payload ID, MAC/IP/Topic, TLS/PUBACK/retain alone insufficient; if proof absent auto blocked/review. Use approved existing TLS/CA and exact source route, never credentials in report; do not rotate/modify broker settings or silently fallback. No new device challenge endpoint by default.
5. Nonblocking report path using actual supervisor-compatible tick; resource/cadence limits measured/reviewed before qualification. Host/store/fake clock/fault, real PIO build, disposable broker, actual Enterprise software and HIL separate. Long load/24h/physical timing in Firmware [autotest] only under gates; user manual ≤15 min per stage. Shared sanitized fixture/source/build/schema hashes and review. Prior HW/AT and FWC/FWAT status unchanged.

```mermaid
flowchart LR
    A[Existing store] --> B[Read-only snapshot]
    C[Existing capability / profile] --> B
    B --> D[Bounded serializer]
    E[Approved MQTT ready + effective change] --> F[Nonblocking publisher]
    D --> F
    F --> G[Authorized exact route]
    G --> H[Enterprise discovery & trust]
    I[Supervisor / STOP / plan / sensor / OLED] -. unchanged .-> C
```

## Risk and rollback

| Risk | Mitigation |
|---|---|
| ID recreation / clone | Atomic versioned identity, approved provisioning/review, no silent generation/rebind; verify source proof separately |
| Reconnect stale/replay | current snapshot/session, explicit freshness, no retained queue/replay, fail closed auto |
| Overstated role | only verified profile claims, unknown explicit, no inferred channel count/admission |
| RAM/flash/timing pressure | bounded buffer/queue, no per-send writes, nonblocking ticks and measured baseline; real tests separately |
| Old Enterprise/firmware | additive versioned report; unknown safely ignored, legacy exact routes unchanged, FWC prior semantics unchanged |
| Update/rollback corrupt settings | approved actual storage migration, old/new valid recovery or unknown/no claim, preserve old plan/calibration/safety; no production OTA |

Detailed normative requirements, contract semantics, lifecycle, evidence and matrices in TZ. Do not commit generated secrets, use only isolated fixture test environment. Actual code/build and limits confirmed in FWD-00. No HIL status changed even after software checks.
