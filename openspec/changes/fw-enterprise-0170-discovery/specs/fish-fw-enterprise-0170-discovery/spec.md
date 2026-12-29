# Spec Delta — fish-fw-enterprise-0170-discovery

## Purpose

Additive proposed Firmware compatibility for Enterprise 0.17.0 Device Discovery & Onboarding. FWD-R01…11 and FWD-TC-01…32 augment independent Firmware roadmap, not a new firmware version or duplicated FWC-R. Full TZ and trace/acceptance/CMP matrices in docs/firmware/enterprise-0.17.0. All prior FWC/FWAT/AT and physical admission unchanged; confirm actual scope at FWD-00.

## ADDED Requirements

### Requirement: FWD-R01 — Baseline and contract ownership

Firmware SHALL verify actual repository, approved active FW release, Enterprise 0.17 and prior FWC/FWAT dependencies, contracts, profiles, AT and blockers before implementation. This delta is proposed backlog; only applicable approved stage may proceed. Existing safety/control and hardware evidence remain unchanged.

#### Scenario: FWD-TC-01 — Аудит baseline
- **GIVEN** Доступны исходные packages и actual checkout или он отсутствует
- **WHEN** Сверяются AGENTS.md, HEAD, FW version/Tasmota, FWC, HW/AT and contracts
- **THEN** Фиксируются exact refs, dependencies, gaps, no runtime edits in stage 00; absent source/contract appropriately BLOCKED

#### Scenario: FWD-TC-02 — Граница релиза и старые тесты
- **GIVEN** Есть открытый firmware stage или неподтверждённая native schema и аппаратные блокеры
- **WHEN** Plan new FWD stages and review compatibility
- **THEN** No auto release/version change or HIL; old FWC/AT and hardware status preserved, no proposed wire treated implemented

### Requirement: FWD-R02 — Stable device identity and generation

Native Firmware SHALL expose a persistent opaque device identifier and explicit generation/replacement semantics through the agreed contract. Reboot, reconnect, IP/Topic or OTA change MUST NOT silently change the same identity; reset/replacement or uncertain collision enters review. A claimed ID alone is not trust proof.

#### Scenario: FWD-TC-03 — Стабильный ID
- **GIVEN** Valid provisioned identity stored on confirmed profile
- **WHEN** Simulate cold/warm reboot, reconnect, IP/name change and upgrade/rollback retaining valid identity
- **THEN** Same approved stable identifier and generation, no automatic rebind/controller recreation; build/route change only reported

#### Scenario: FWD-TC-04 — Первичная инициализация
- **GIVEN** No prior identity, approved RNG/provisioned identifier and storage available
- **WHEN** Create identity once via approved initialization then restart repeatedly
- **THEN** Valid unique opaque stable ID recorded atomically once; no secret/MAC-derived trust, no flash write per boot/connect

#### Scenario: FWD-TC-05 — Сброс/клон/коллизия
- **GIVEN** Factory reset, replacement, copied identity or inconsistent identity generation
- **WHEN** Model reset and reconnect in disposable fixture
- **THEN** Explicit new identity/generation or review according to ADR; unknown/conflict not trusted auto, no inherited bindings/plans/admission

### Requirement: FWD-R03 — Identity durability and fail-closed recovery

Identity SHALL use the actual versioned durable storage with atomic initialization/recovery and bounded writes. Corrupt/missing/incompatible or interrupted identity state is explicit and not silently regenerated as reliable; no disturbance of calibration, plan, safety, config revision or previous persistence guarantees.

#### Scenario: FWD-TC-06 — No-op wear
- **GIVEN** Identity already persisted, simulated repeated reports/reconnects and no-op config
- **WHEN** Read and announce identity across simulated cycles
- **THEN** Write count unchanged; current identity and revision read-only, no extra flash writes solely for discovery

#### Scenario: FWD-TC-07 — Прерывание записи
- **GIVEN** Versioned old/new store, fault injector for partial write/CRC/error
- **WHEN** Interrupt first initialization or migration and reload
- **THEN** Last valid same identity or explicit identity unavailable/review, not fresh trusted ID or false PERSISTED; existing data preserved

#### Scenario: FWD-TC-08 — Upgrade/rollback
- **GIVEN** Existing firmware record with plan/calibration/safety and unknown/missing identity version
- **WHEN** Migrate or roll back fixture/host storage
- **THEN** Compatible old/new recovery or explicit fail-closed; no silent identity reassignment or unsafe resume, no reset other settings

### Requirement: FWD-R04 — Versioned bounded discovery announcement

Native Firmware SHALL serialize an agreed versioned, bounded, allowlisted announcement containing identity claims, build/schema, board/profile, declared channel/sensor/display/functions and periodic groups/current interval with config/time quality. Unknowns are explicit; no secrets, invented capabilities, or undocumented wire names.

#### Scenario: FWD-TC-09 — Golden report
- **GIVEN** Confirmed profile, actual build/schema and optional sensor status
- **WHEN** Serialize approved native fixture and parse in Enterprise adapter
- **THEN** Types/units/role/version/identity/group metadata correct, evidence source and current config separate, no guessed data

#### Scenario: FWD-TC-10 — Unknown version/field
- **GIVEN** Unknown board/optional field, incompatible version, malformed or oversized data
- **WHEN** Generate bounded report or parse negative fixture
- **THEN** Unknown/N/A or explicit unsupported/reject; no fallback fake 0, autobind or unsupported feature

#### Scenario: FWD-TC-11 — Privacy and payload limit
- **GIVEN** Test credentials/config, maximum declared channels/fields and constrained buffer
- **WHEN** Serialize and capture allowlisted payload, inject sensitive/unrecognized fields in fixtures
- **THEN** No secret/auth/password/private key/raw full status/network credentials; bounded buffer and clear drop/diagnostic reason

### Requirement: FWD-R05 — Profile-bound channels and sensor roles

Announcements SHALL describe logical channel IDs/roles from verified profile and actual configuration, not infer feeder count from POWERn. Sonoff candidate is one controller with four channels only as supported; TTGO POWER2 is display. Unknown roles/limits remain unknown, claims do not grant hardware admission or dose facts.

#### Scenario: FWD-TC-12 — TTGO roles
- **GIVEN** Approved TTGO T12 fixture, POWER1 LED test relay, POWER2 OLED, HX711 status
- **WHEN** Produce and parse metadata
- **THEN** One logical actuator candidate and separate display, sensors as available; no second feeder, no weight/calibration or electrical proof

#### Scenario: FWD-TC-13 — Sonoff vs unknown ESP
- **GIVEN** Sonoff candidate profile and another unknown ESP8266/ESP32 fixture
- **WHEN** Parse role declaration with/without verified count
- **THEN** One controller and 4 claimed logical channels only in supported profile, unknown count/limits explicitly unknown; no physical admission

#### Scenario: FWD-TC-14 — Capability drift
- **GIVEN** Version/config change or contradictory role/channel report under same verified binding
- **WHEN** Send new metadata revision/fixture
- **THEN** Report changed observed values, no silent controller role/map/approval or command changes, conflict evidence to server

### Requirement: FWD-R06 — Passive announcement triggers and delivery

Firmware SHALL publish announcement only after approved MQTT connection ready and meaningful effective capability/config change, with bounded coalescing/retry and non-retained freshness semantics. Optional heartbeat must be explicitly agreed and bounded. No active query, registration command, control/config effect, stale queued replay or announcement-induced flash write.

#### Scenario: FWD-TC-15 — Connect and changed metadata
- **GIVEN** Configured profile, broker connection transitions and one effective metadata change
- **WHEN** Simulate TLS-connected ready, no-op change, actual change and reconnect
- **THEN** One bounded initial fresh announcement per eligible session, coalesced meaningful updates, no publish for no-op or before ready; normal periodic cadence unchanged

#### Scenario: FWD-TC-16 — Reconnect storm & queue
- **GIVEN** Disposable TLS broker drops transport and stored report is stale, several changes while offline
- **WHEN** Reconnect, resubscribe and accept next valid publish
- **THEN** Fresh current session snapshot, old pending frame discarded, bounded retry/backoff and no unbounded queue or repeated flash writes

#### Scenario: FWD-TC-17 — Independent heartbeat
- **GIVEN** Configured T, periodic STATE/SENSOR, discovery/forced event bursts, optional heartbeat disabled or agreed
- **WHEN** Run clock through publication and config change
- **THEN** Discovery classified event, never counts as periodic T or changes expected/sample/retention. No active diagnostic publish/read actions

### Requirement: FWD-R07 — Session, freshness and replay boundaries

Firmware SHALL expose verified session/boot and time-quality semantics per agreed freshness contract, discard stale announcement frames and separate boot/session/identity generations. Retain flag, TLS, QoS or payload ID alone MUST NOT prove freshness or ownership. Without demonstrable binding/session proof, trusted auto remains blocked.

#### Scenario: FWD-TC-18 — Смена сессии
- **GIVEN** Same persisted ID, independent boot/session refs, valid clock or documented approved monotonic session proof
- **WHEN** Model boot/reconnect and delayed old frame
- **THEN** Fresh session distinguishable, old frame not resent by firmware; server trust only with proved current route/session, no flash write per session

#### Scenario: FWD-TC-19 — Invalid clock and retain/replay
- **GIVEN** Unknown time, expired/retained/queued/DUP frame, malicious claimed ID in test broker
- **WHEN** Reprocess in fixture and server adapter
- **THEN** Unknown/old observations never fresh online or trusted auto; missing proof fails closed, no silent registration; ordinary delivery flags not proof

#### Scenario: FWD-TC-20 — Exclusive route vs shared credentials
- **GIVEN** Disposable broker with authorized exact slot binding and negative other source/clone fixture
- **WHEN** Deliver allowed vs shared/revoked/foreign route reports
- **THEN** Correct provenance and bounded deny, auto eligibility only if actual server-side proof valid; no payload auth claim, no new challenge command by default

### Requirement: FWD-R08 — Secure source configuration and read-only discovery

Discovery SHALL use existing approved TLS/CA and exact source route/provisioning; firmware MUST NOT publish credentials, accept onboarding control/config writes, modify broker/ACL/settings, enable outputs or bypass prior admission. Enterprise owns registry, policy, trust and registration. Denied/unknown source stays pending or blocked.

#### Scenario: FWD-TC-21 — Approved TLS path
- **GIVEN** Isolated TLS broker, existing approved CA/config and test slot
- **WHEN** Connect and publish only allowed announcement route
- **THEN** No new subscribe/command/config path or broad wildcard, no secrets/logs; wrong route/unknown CA denies

#### Scenario: FWD-TC-22 — Onboarding no device command
- **GIVEN** Candidate observed/registered manually/trusted auto/batch on disposable Enterprise
- **WHEN** Run server flow and record all broker messages and FW state
- **THEN** No discovery-originated config/control/plan/OTA/Power/Restart or authorization/relay change, old gates intact

#### Scenario: FWD-TC-23 — Revocation / source spoof
- **GIVEN** Revoked or wrong certificate/slot, payload impersonation and unsupported schema in isolated fixtures
- **WHEN** Attempt discovery and registration
- **THEN** Denied connection or pending/conflict, no credential fallback or silent rebind, no additional trust granted by Firmware

### Requirement: FWD-R09 — Nonblocking resources and local safety

Discovery SHALL be a bounded nonblocking reporting path independent of sensor acquisition, STOP/supervisor, relays/OLED, dosing and local plan. Reconnect and publication failures shall not block safety or resume feed; record actual resource budgets, avoid unnecessary flash and verify regressions separately from HIL.

#### Scenario: FWD-TC-24 — Fake clock/wrap and scheduler race
- **GIVEN** Actual supervisor/host module, fake monotonic clock, active modeled feed and safe state
- **WHEN** Generate bursts, timer wrap, disconnect, force read and STOP test fixture
- **THEN** No blocked execution/restart/unsafe relay/dose/plan effect; compare baseline and actual budgets, no hidden acquisitions skipped

#### Scenario: FWD-TC-25 — Build and worst cadence load
- **GIVEN** Confirmed target environment and synthetic reports at max approved field/count/rate, broker outage
- **WHEN** Build PIO, run disposable 30 min baseline/burst + long automated soak plan
- **THEN** Record ELF/bin SHA, size/heap/queue/cycle metrics as available; no unbounded leak/queue or extra flash writes; HIL/resources actual separate

#### Scenario: FWD-TC-26 — Actual HIL qualification gate
- **GIVEN** Physical TTGO LED stand or other profile not separately admitted
- **WHEN** Plan latency/STOP/GPIO/HX711/OLED/24h reconnect & persistence tests
- **THEN** No active hardware test without explicit approval; BLOCKED L5, if later admitted separate instrumentation and prior blockers remain

### Requirement: FWD-R10 — Backward compatibility and 0.16 independence

Native discovery SHALL be additive and versioned, preserve legacy approved Tasmota and Fish 0.16 telemetry/config semantics, exact bindings and events; unknown schema observe-only, registered routes take precedence. Announcement shall not prove applied/persisted interval or change sampling/retention, plans or prior permissions.

#### Scenario: FWD-TC-27 — Legacy backward compatibility
- **GIVEN** Ordinary Tasmota fixture on exact approved route, old Enterprise 0.16 and registered virtual controller
- **WHEN** Send STATE/SENSOR/INFO/LWT unchanged and native event if supported
- **THEN** Legacy works without FW update, 0.16 collector handles existing mapping as before, unknown new report safely ignored; virtual isolation unchanged

#### Scenario: FWD-TC-28 — Publication evidence independent
- **GIVEN** Native announcement current period/config revision and existing MON-12 readback/ACK lifecycle
- **WHEN** Send event, change T by approved fixture control path and server S/retention independently
- **THEN** Metadata is not correlated ACK/PERSISTED, old FWC evidence rules unchanged, expected T only approved per MON-12, no discovery-induced writes

#### Scenario: FWD-TC-29 — Registered / replacement
- **GIVEN** Established mapping, reboot/IP/version/Topic rename/factory reset/conflict fixtures
- **WHEN** Deliver new report and compare old/new binding
- **THEN** Same authorized controller persists for normal reconnect, ambiguous/changed binding review or deny; no auto resurrection or old-config inheritance

### Requirement: FWD-R11 — Shared fixtures, acceptance and handoff

Firmware SHALL deliver shared versioned golden/negative fixtures with source/build/schema hashes, host/build/disposable MQTT/Enterprise evidence separated from physical HIL, actual gap/admission and traceability. 0.17 server tests remain server-owned; no test-only mock proof, no changed hardware status or next release without owner.

#### Scenario: FWD-TC-30 — Full software integration
- **GIVEN** Actual 0.17 Enterprise isolated stack available, approved synthetic/host firmware fixture, original 0.16 suite
- **WHEN** Receive announcement, detect and register trusted or manual, compare monitoring and no-side-effect states
- **THEN** Actual server cases and scope separately, one controller, no hardware claim; if stack absent integration BLOCKED and fixture only explicitly

#### Scenario: FWD-TC-31 — Evidence and handoff
- **GIVEN** Host/build/fixture tests run on exact commits, unavailable physical profile/native server or FAIL
- **WHEN** Generate matrix, JUnit/Allure/artifacts and repro, share to Firmware [autotest] and Enterprise
- **THEN** No fake PASS, actual result per level/build, all blockers retained, separate long checks, no auto version/next stage

#### Scenario: FWD-TC-32 — Real device evidence
- **GIVEN** Specific build/board/profile and real broker route admission absent by default
- **WHEN** Prepare HIL validation read-only evidence and resource/reboot plan, no activation
- **THEN** BLOCKED pending separate authorization; if later approved only specific real identity/reconnect/measurement proof, no production or change of hardware gates

