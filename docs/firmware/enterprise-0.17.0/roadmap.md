# Firmware roadmap supplement — Enterprise 0.17.0
Status PROPOSED / NOT_STARTED; FWD substage numbers are not Firmware versions. Do not start another active release. FWD-00 documentation/audit may proceed, runtime only after actual active Firmware gate and dependencies. Current accepted FWC evidence and active roadmap authoritative, no hardware promotion.

| FWD stage | Output | Dependency / gate |
|---|---|---|
| FWD-00 | Source audit, OpenSpec, ADR and actual version placement | Owner review, docs only |
| FWD-01 | Stable identity/generation and persistent storage | Existing ID/approved storage; real durability depends on storage release; host/fault and owner |
| FWD-02 | Versioned passive report, profile/roles, fixtures | Actual schema/target, contract review |
| FWD-03 | MQTT ready/effective change and session freshness | Approved TLS/route, safe transport; disposable tests, owner |
| FWD-04 | Security, nonblocking resources and safety regression | Host/target build/load; HIL separately BLOCKED, owner |
| FWD-05 | Legacy/0.16 regression, actual Enterprise 0.17 software integration if available, qualification/handoff | Shared contract/actual server; fixture vs real, owner |
| FWD-06 | Final report, matrices, Firmware + Enterprise handoff | No auto version/next release; owner |

Suggested placement only: FW 0.8.0 MQTT for report/session, FW 0.10.0 Persistence for actual durable identity, FW 0.12.0 Qualification for real checks. If existing storage is already approved, reuse; if not, model/fixture only until storage dependency. FWC-00…06 and FWAT-00…06 stay as separately agreed plans. Integrate additive deltas into current approved release with traceability if overlap, not a second active release. All AT-001…022 and newer cases preserved. No firmware 0.17.0 default.
