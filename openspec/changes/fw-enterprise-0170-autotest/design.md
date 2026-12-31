# Design — FWDA test process

## Goals / Non-goals

Проверка product oracle FWD-R01…11 и FWD-TC-01…32 на уровне фактической среды. Preserve old FWC/FWAT/AT and physical admission. No new MQTT protocol, application control, firmware release or HIL authority. FWD-00 approved contract and runtime dependency gate; until then static/fixture work where applicable. FWDA-00 is test audit; not FWD-00 substitute.

## Тестовая архитектура

```mermaid
flowchart LR
  A[Actual Git baseline and contracts] --> V[Preflight and gates]
  V --> H[L0 fixture and L1 real host]
  V --> B[L2 target compile]
  V --> M[L3 disposable TLS broker]
  M --> E[L4 actual Enterprise software]
  H --> R[Run evidence and traceability]
  B --> R
  M --> R
  E --> R
  V -. blocked by default .-> P[L5 exact hardware]
  P -. separate qualification only .-> R
  R --> Q[Owner review]
```

Test-owned broker with exact topic allowlist/credentials and ephemeral CA, test-owned DB/queues/project/network; no live routes, no broad ACL to bypass tests. Positive and negative producer on separate isolated routes, capture exact allowed topics with positive control, collect broker logs and server DB/outbox state before/after. Reuse actual serializer/host modules and approved firmware fixtures; no synthetic implementation replacing tested code. Use clock/store fault adapters only in host test hooks; negative payloads synthetic, no commands towards real hardware. Separate real service, simulated publisher, compiled binary, actual hardware in provenance. No flash/restart physical even for smoke.

```mermaid
sequenceDiagram
 participant V as Runner
 participant B as Disposable broker
 participant F as Actual software or labelled fixture
 participant E as Actual Enterprise
 V->>V: Preflight scope / contract / identity
 V->>B: Start isolated TLS test service
 F->>B: Approved passive report
 B->>E: Delivery
 E->>E: Verify source / freshness / policy
 V->>V: Assert candidate or review, no command
 F->>B: Reconnect or changed report
 V->>V: Assert dedup, route, state, telemetry independence
 V->>V: Save sanitized artifacts / scoped cleanup
```

## Decision: test-level separation

| Level | Evidence | Restriction |
|---|---|---|
| L0 | validated schema, static source or labelled fixture, docs | no runtime |
| L1 | actual compiled host module, deterministic hooks | no real device timing/durability |
| L2 | actual target compilation, binary/map/SHA | no run or physical proof |
| L3 | real isolated broker, actual client or labelled fixture | broker proof not native FW proof on fixture |
| L4 | actual Enterprise service with actual DB/MQTT | server behavior at recorded source level, not full ONB acceptance |
| L5 | exact admitted board/build | BLOCKED; separate authorization |

Execution rows are level-specific projections of original test cases. One case can have successful L1 and blocked L5; avoid collapsing to PASS. FWD-TC-26/32 HIL-only, no invented software variant. Dry-run refusal test is process gate, not hardware test. Missing native software or E17/E16 stack yields corresponding required evidence BLOCKED, lower-level actual assertions remain separately reported. All 7 L5 rows blocked, including mixed 05/07/08/13/25.

## Decisions: tests and scheduling

- Use existing repository runner, pytest/C++ host/UBSan/PlatformIO and disposable TLS fixture infrastructure if actually provided. Record exact dependency versions/paths, seed and git status. No invented commands.
- Firmware identity persistent semantics/actual metadata route and version are approved by FWD-00 with Enterprise. Test data uses approved fields; contract illustrations not production names.
- Negative cases include route/identity/retained/replay/clock and unexpected fields, wrong CA, revoked binding. TLS/PUBACK/retain flag not identity or fresh proof. Respect existing ACL and verify no fallback; auto eligibility requires actual approved source proof.
- Long suites tagged separately, scheduled manually/CI as agreed. Baseline ≥30 min, discovery burst ≥5 min, 24h actual wall-clock software soak; HIL long checks separately gated. Use approved rates/thresholds, measure before/after resource counters. No unsafe retries or false completion.
- Runner statuses and evidence per case/profile/build, not per package; P0 safety/security failure stops stage. Positive control for no-command and fail-closed assertions. Preserve historical results. New runtime defects tracked separately; no bypass of actual owner review.
