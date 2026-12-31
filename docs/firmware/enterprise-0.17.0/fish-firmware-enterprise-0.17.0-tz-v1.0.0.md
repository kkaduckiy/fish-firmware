# Fish Firmware × Enterprise 0.17.0 — Discovery & Onboarding

**Дополнительное ТЗ v1.0.0**, 26.12.2026. Сфера: Fish Firmware (Firmware [chat]); длительные тесты — Firmware [autotest]. Target Enterprise 0.17.0, не версия прошивки. Статус PROPOSED / NOT_STARTED; FWD-00…06 proposed stages, 11 требований FWD-R, 11 AC, 32 сценария, 22 строки compatibility. Все аппаратные блокеры сохранены. Фактический актуальный Git/build проверяется на FWD-00.

## 1. Цель и границы

После настройки разрешённого MQTT контроллер автоматически передаёт серверу информационный отчёт, позволяющий Enterprise обнаружить его и предложить регистрацию, заполнить характеристики и список логических каналов. При перезагрузке, восстановлении сети, изменении IP и штатном обновлении firmware должен оставаться тем же устройством. Новое устройство может появиться в реестре до создания controller row; **прошивка не регистрирует себя самостоятельно и не получает разрешение на кормление**.

Базовые условия из Enterprise 0.17.0 v1.0.0, firmware-handoff.md, ONB-01…08: discovery read-only intake approved broker/slot/exact route, default DISCOVER_CONFIRM upon source enable, MANUAL unchanged, trusted automatic registration only verified exclusive binding and fresh proof. Candidate hydration, role/channel proposals, user review and audit remain on server. Shared credentials, unknown profile, identity collision, unknown freshness never automatically trusted. Legacy Tasmota works passively with approved existing STATE/SENSOR/INFO/LWT categories and exact FullTopic; native upgrade not mandatory for basic discovery.

Previous 0.16.0 FWC-R01…07, FWC-TC-01…22, FWC-AC/CMP, FWAT/AT and physical status unchanged. Discovery announcement is not an interval command/readback/ACK; does not change TelePeriod, MON-11 sampling/retention, expected cadence or safety. No new actuator operation, OTA implementation, remote WiFi/broker/ACL/CA setting, network scanning, generic diagnostics query, auto association/credential enrollment server UI or alternate control path. Do not copy upstream Tasmota control defaults into Fish safety states. Native exact schema and feature flag/target need actual approval; not presume previous FWC implementation.

## 2. Source baseline, versions and target profiles

Immutable source packages in reference/packages/: Enterprise 0.17.0 OpenSpec v1.0.0, Firmware 0.16 compatibility v1.0.0 and Firmware 0.16 autotest v1.0.0. Enterprise package contains authoritative 0.16 v1.2.0 and Q/FMEA/hardware baseline; original Firmware package contains previous contracts and both blocker registers. reference/enterprise-0.17.0-firmware-handoff.md byte-exact source, reference/firmware-baseline/, reference/firmware-autotest-baseline/ historical docs. No full historical source archive/.env or secrets included.

Source docs.12 historical observation: FW 0.5.0 stage06c, 19 HX711 host suites PASS, actual ESP8266 target/HIL pending; no claim current code state or successful release. LilyGO TTGO T12 ESP8266 v1.4 / Tasmota 16.1.0 / environment fish-esp8266-ttgo-t12 historical; relay LED stand POWER1 and POWER2 OLED, HX711 calibrated vs raw, no actual actuator claim. Sonoff 4CH PRO and ESP32 profiles require board/SoC/build/revision/mapping verification. Current repo authoritative, preserve any newer work/evidence. Verify AGENTS (incl nested), workflow current release, Tasmota version/upstream source, PlatformIO/custom XDRV ID, actual protocol and block statuses.

Suggested placement (not authorization): existing FW 0.8.0 MQTT for announcement/contract/session, FW 0.10.0 Persistence for actual durable identity migration/recovery if not already implemented, FW 0.12.0 Qualification for real evidence. If actual FW already has stable storage and capability, reuse and verify, do not duplicate. If storage dependency not accepted, model/fixture/host work may proceed on approved stage but real stable ID/durability/trusted auto remain BLOCKED. Do not jump ahead of active 0.5/0.6/0.7/0.9 etc or change Firmware version to 0.17.0/Tasmota upstream version. One active release; this change backlog until owner places it. Stage FWD-00 audit allowed, actual runtime only with accepted active FW change/confirmed dependency. No automatic release advance.

## 3. Архитектурная схема и ответственность

```mermaid
flowchart LR
    A[Approved profile and config] --> C[Read-only metadata snapshot]
    B[Existing identity store] --> C
    C --> S[Bounded serializer]
    E[Existing MQTT lifecycle / verified TLS] --> P[Nonblocking publisher]
    S --> P
    P --> M[Authorized exact broker route]
    M --> D[Enterprise discovery reader]
    D --> R[Candidate registry / trust decision]
    R --> N[Existing registration and monitoring]
    X[Existing supervisor / STOP / plan / HX711 / OLED] -. independent .-> A
    K[MON-12 typed configuration path] -. unchanged .-> A
```

Firmware exports read-only snapshot of known effective config and supported capabilities; never reads/writes operator's Enterprise DB, source policy or facility ID as trusted. Device local identity and server controller UUID are different; brokerKey/verified source and facility determined by Enterprise, not a payload. Server registration result does not trigger a device process or allow outputs. No MQTT subscription/handler for registration commands is added. Reuse 0.16 versioned capability event if same semantics and compatible; otherwise additive new versioned discovery report with agreed exact route. Confirm existing XDRV callback ordering and MQTT ready state; no blocking network in loop, no forcing PUBACK wait in supervisor tick. Avoid new dependencies/plugins if native code and current toolchain suffice.

## 4. Постоянная идентификация и generation

### 4.1 Семантика

- Stable device ID — opaque immutable logical identity assigned once at a controlled initialization/provisioning step, using actual existing trusted persistent ID if meets semantics. If generating new ID, use reviewed entropy/ID mechanism supported by target and validated format, not random default at every boot, MAC/IP/topic/hostname/clientId as sole identity. Do not treat ID itself as authentication. Never use public payload identifiers as credentials. New ID validity only after committed validated storage. If identity missing in a legacy install with no initialized record, controlled one-time migration/explicit provisioning; distinguish uninitialized and corrupt/unknown previously initialized state. No silent trusted regeneration when a stored record is corrupted or unrecognized.
- Stable across correct reboot/cold/warm, Wi-Fi/MQTT reconnect, IP/DNS or display name change, supported upgrade/rollback retaining valid record. Identity generation distinguishes explicit reprovision/factory reset/replacement semantics per approved ADR. Changes Topic/credentials/actual board do not imply automatic rebind or change ID by convention. If factory reset wipes identity or invalidates source proof, allow only new explicit provisioning and server review; choose new ID or preserved stable ID with new generation according to actual documented reset path. No inherited old controller/plan/remote config/admission. Cloned/colliding IDs are conflict for Enterprise; report cannot resolve; no hidden automatic ID merge or reuse after archive.
- Separate stable identity, identity generation, volatile bootId/sessionRef, configRevision and report/update sequence. Fresh boot/session may be distinct after reboot and reconnect; do not write flash for every connection/session sequence or heartbeat. Actual session/token source, wrap/restart and entropy constraints audit; no reliance on a reused counter alone or reported time as authentication. Existing FWC session/revision preserved. Incomplete proof -> unknown/pending (manual review if permitted), no trusted auto.

### 4.2 Durable state and migration

Audit actual Tasmota Settings/LittleFS and Fish persistent record storage; do not choose new partitions or rewrite unrelated settings without ADR. Store small versioned ID record with integrity check, revision/generation and atomic commit/recovery using established A/B/valid-copy policy or equivalent supported by actual implementation. No record validity before actual commit/readback according to FWC-R06. Use side-effect counter/store fault injection for init/no-op/flash wear; power loss/restart proof distinct. Identity read on each report, writes only explicit initial provisioning/migration/reprovision with approved reason and successful atomic update, not on publication. Crash/corrupt record recovers same last valid identity or reports identity unavailable/review; no fake new ID, no blind reset, no overwriting calibration/plan/config revision/safety. Older firmware compatibility: reserved/isolated record or documented migration/rollback; unsupported old build may remain passive legacy and identity unverified but no manufacture of new identities or destructive down migration. Real storage/brownout/OTA/HIL separately admitted; prior HW-10 remains even if software tests pass.

```mermaid
stateDiagram-v2
    [*] --> Load
    Load --> Valid: verified existing record
    Load --> Uninitialized: explicit initial state
    Load --> Unknown: corrupt or incompatible
    Uninitialized --> Initialize: approved provisioning/migration
    Initialize --> Valid: durable commit verified
    Initialize --> Unknown: failure or ambiguous commit
    Valid --> Valid: reboot / reconnect / report no writes
    Valid --> Review: explicit reset / replacement / mismatch
    Unknown --> Review: no trusted identity
    Review --> Initialize: separate approved procedure
```

## 5. Информационный отчёт: semantic contract (не утверждённые wire names)

Propose one versioned native announcement separate from existing STATE/SENSOR periodic streams and LWT; no generic Status dump. Field labels below illustrative; confirm exact names/schema/routing/version with Enterprise owner (stage 06) and existing Firmware contract at FWD-00, do not implement invented routes directly. Canonical serialization/types/units, max bytes, bounded arrays/strings, optional/unknown semantics, compatibility negotiation and schema hash; no arbitrary nested JSON from Tasmota. If unsupported/unknown version no capability claims or automatic registration. Parser tests mostly Enterprise, serialization/actual source proof Firmware. Golden fixtures use synthetic IDs and no secrets.

| Semantic field | Type / obligation | Источник и ограничение |
|---|---|---|
| schemaVersion, protocolVersion | Versioned required | Approved actual negotiation; not Fish/Tasmota version substitute |
| stableDeviceId, identityGeneration | opaque ID + explicit generation when valid | persisted record; unavailable/unknown explicit; only a claim until verified by server |
| boot/session reference, sequence, timeQuality | versioned according actual contract | Separate volatile process/connect identity; clock invalid explicit, no flash per event |
| device model, boardRevision, soc | optional string/enum with unknown | Confirmed actual profile; no guess based on generic MCU |
| firmwareBuild, firmwareVersion, Tasmota version | version/build identity separately | compiled/injected actual code version; no Enterprise version assignment |
| logicalChannels | bounded array of stable logical IDs and roles, mechanisms/features | roles ACTUATOR/DISPLAY/OTHER/UNKNOWN or actual enum; supported not approval, no GPIO/limits guessed |
| sensor capabilities/status | bounded list, type and quality | HX711 presence vs calibrated valid data; no claim of actual feed; no calibration coefficients needed for discovery |
| display capability | supported/unknown, optional separate state | OLED hardware role only; do not count as actuator |
| periodicGroups and current interval, configRevision | according 0.16 FWC, metadata | Reported values only; not ACK/PERSISTED, not new period setting; groups actual supported |
| announcement cause / freshness metadata | connect, meaningful effective change, optional approved heartbeat | Keep event class separate from periodic/forced, actual freshness server-owned |

Privacy: no broker login/password, tokens, private keys/CA contents, WiFi password/SSID/network secret, raw deviceConfig/Status6/full STATUS, calibration or plan dumps, admin credentials, challenge secrets. Only approved metadata; optional IP/MAC if existing separately authorized telemetry and needed by server, not required in new announcement nor trust proof. Avoid leaked sensitive logs during serialization errors; size/depth/rate checks and drop reason/payload metadata, not raw untrusted secret. Version/target-specific limits confirm on 00, ESP8266 RAM constrained. No active diagnostic query introduced.

### 5.1 Profile semantics

| Профиль | Объявление возможностей | Ограничение |
|---|---|---|
| TTGO T12 ESP8266 v1.4 prototype | POWER1 logical test actuator (LED), POWER2 display SH1106, HX711 if actually supported | Never map POWER2 to second feeder; calibrated/raw and quality distinguish, prior GPIO/STOP blockers |
| Sonoff 4CH PRO candidate | One device/stable ID, four logical actuator candidate roles only with confirmed supported profile | No claim actual channels/polarity/concurrency/physical admission until hardware proof; if unsupported count unknown |
| ESP8266/ESP32 other | actual board revision, verified capabilities only | no transfer from TTGO or Sonoff, unknown count stays unknown |
| legacy Tasmota | Passive allowed STATE/SENSOR/INFO/LWT, actual FullTopic | no need to install native FW; no native stable identity/role/proof made up |
| simulation | fixtures marked SYNTHETIC | not a real physical profile or admission; existing virtual sim unchanged |

Firmware capability changes report a new effective snapshot/revision (e.g. accepted local setting or supported FWC config change, updated build); no automatic switching output role, profile, relay count, calibration, GPIO decisions or publishing configuration command. Enterprise shows reported vs confirmed mapping and drift; current FWC remote admission revalidated by server if necessary. Access to relay state and real dose ledger governed by earlier requirements; announcement never creates operational fact.

## 6. Публикация, cadence и отказоустойчивость

1. When existing approved MQTT connection ready (actual TLS validation/connected state and eligible source route, not merely WiFi associated), schedule fresh announcement of current snapshot. Use agreed non-retained publish and QoS according to verified broker/client behavior. Do not change global FullTopic, route prefix, credentials, LWT/TelePeriod or existing config/control topics. Actual tele/<Topic>/STATE/SENSOR/INFO/LWT legacy candidate paths only; exact approved native route chosen in ADR, no wildcard or active discovery subscription. MQTT PUBACK is transport—not device registration, proof, persistence or delivery to intended app.
2. Meaningful effective change in approved metadata (firmware/build after boot, actual supported config changed; not user draft, no-op or transient sensor sample, no per-weight loop) triggers bounded coalesced announcement. Optional periodic discovery heartbeat explicitly agreed and bounded/off by default; existing 0.16 telemetry cadence independent. Use current event hook and monotonic scheduler, cap one pending current snapshot/coalescing (proposal), bounded send attempts/backoff and jitter/rate budget confirmed at 00. If offline do not queue stale report for later replay; recompute current snapshot after new session. On reconnect discard old session frames, never republish stale old generation. Do not alter Tasmota global retain/queue settings to make discovery work without auditing prior protocol. If actual transport can't prevent ambiguous queued/replayed delivery, mark freshness unknown and block trusted auto.
3. Connect/meaningful effective change does not write flash or alter plan/supervisor/OLED/relay. Do not emit report before safe store/identity and actual readiness; if identity missing, report truthful observe-only/unknown if contract permits or suppress native report and keep legacy passive. Oversize/serialization/network error explicit bounded metric or existing safe diagnostic; no busy spin or retry forever; acquisition and STOP handled unchanged.
4. FWC config/set/readback and actual durable config revision remain independent: announcement reported interval is observational metadata, not correlated operation ACK or evidence of remote PERSISTED. Server MON-11 T/S/retention independent; discovery/forced reports/events do not count toward periodic expected coverage. Do not automatically publish post-registration config, modify T/S or send readback. For device without native report, allowed legacy can still be found via verified existing telemetry.

```mermaid
sequenceDiagram
    participant F as Firmware
    participant M as Approved TLS broker
    participant E as Enterprise
    F->>F: Load valid ID/config; safety unchanged
    F->>M: Existing MQTT connection
    M-->>F: Connection ready
    F->>F: Build bounded current snapshot
    F->>M: Passive non-retained discovery report
    M-->>E: Allowed delivery
    E->>E: Validate provenance, freshness, dedup and policy
    E->>E: Candidate / manual or trusted auto registration
    Note over F,E: No onboarding command or automatic control admission
    F-->>M: Existing periodic telemetry
    F->>F: Meaningful committed metadata change
    F->>M: Coalesced new report
    Note over F,M: On disconnect discard stale pending frame; new session recomputes
```

## 7. Доверие и безопасность

Secure existing MQTT client/config/CA and exact route binding; no autonomous credential provisioning/rewriting, no credential fallback or shared login elevation, no anonymous/wide ACL, no new command handler. Controlled onboarding slot or approved source route configured by administrator, proof verified in Enterprise at trust decision (broker external procedure may be required); do not presume subscriber sees publisher principal. Device stable ID/public bootId/TLS/retain=false/QoS/MAC/IP/Topic alone do not prove ownership or freshness. Auto requires verified exclusive route-to-principal or separately approved authenticated native enrollment proof, bound to slot/identity generation and fresh session; if proof can't be established (legacy often so), explicit manual review/blocked, no unsupported challenge endpoint. Actual identity/clock/security protocol negotiated before runtime. No REGISTER, APPROVE, CONFIG, POWER, Restart, Backlog, OTA or hardware activation path from discovery. Server may audit and display; device never writes candidate or learns trusted registration state as authority. Existing FWC MON-12 authorized typed commands stay unchanged on independently approved profiles; no discovery expansion. Existing local STOP/safety and autonomous plan ≤24h unchanged even in network failure. No production broker/physical connection switches by this package.

## 8. QA, ресурсные ограничения и аппаратный допуск

Use existing C++ host/UBSan, real target PlatformIO builds, Python/pytest/disposable TLS Mosquitto fixture integration, real disposable Enterprise if available, Firmware [autotest] with separate HIL gate. Test unit/storage fault and boundaries, real serializer not parallel fake implementation, compile with documented env, SHA256 ELF/bin/source commit/map/size. Positive/negative ACL exact routes, bad cert, shared/foreign/revoked binding, retained/replay/clock unknown, duplicate/collision, reboot/IP/version/rename/reset, roles/HX711/OLED and no command publish. Verify prior FWC-R01…07 and FWC/AT tests applicable, no duplicate IDs. Actual hardware target, power-loss, GPIO pulse/STOP timing, physical HX711 and real native proof separate; no claiming HIL via model/build/fixture. All previous statuses unchanged; new HIL-only FWD-TC-26/32 BLOCKED absent separate approval, other mixed tests software NOT_RUN and physical subcase separately BLOCKED until admitted. Long tests 30 min baseline, reconnect/bursts and 24h soak automated separately, no manual burden. Resource budget actual profile and approved minimum cadence; monitor min heap/trend, stack/queue where available, message bytes/rate/latency, loop/acquisition/STOP budget baseline before/after, boot/watchdog/errors, flash write count and size/ELF; no invented numerical safety threshold, agree before run. Old FWC and ONB server capacity independent, coordinate actual Enterprise load 100 controllers/400 channels/4000 ops/day, MON 0.16 2 periodic msg/min/controller + discovery bursts ≥5 min and ≥30 min baseline in disposable synthetic test; no claim firmware board resource proof from server load. HIL only on exact board/build after separate admission and instrumentation/lock; standard LED stand unchanged. No repeated warning unless stand changes.

Per result: test ID/links, exact commit/bin SHA/profile/source/fixture version, run ID/seed/time/actual level, expected/observed, sanitized MQTT trace and assertions, status PASS/FAIL/BLOCKED/NOT_RUN/SKIP/N/A with reason and Allure/JUnit/metrics; no hidden previous FAIL, no transferred evidence across builds. Distinguish L0 schema, L1 host/model, L2 target build, L3 broker, L4 actual Enterprise software vs fixture, L5 admitted physical. HIL not in default CI; test runner dry-run/explicit opt-in; no live config writes or reboot/flash without separate approval. Keep evidence and results separate. P0 safety/security failure stops stage, report and fix only approved scope. Firmware [autotest] gets linked cases and fixtures; current task is Firmware runtime requirement + test harness/handoff, not separate HIL authorization.

## 9. Матрица совместимости и критерии

compatibility-matrix.csv/.md (FWD-CMP-01…22), test-cases.csv (FWD-TC-01…32), acceptance-matrix.csv (FWD-AC-01…11), traceability.csv with FWC/AT/ONB refs. Each row has actual profile/build/evidence fields, source classification NOT_RUN/BLOCKED and admission unchanged. Original CMP-01…17/FWC/FWAT/AT are not replaced. Verify not only source code, actual messages and behavior; when dependencies absent block, don't claim native wire ready or Enterprise UI/RBAC/registration PASS by firmware unit. Enterprise-side ONB-05/07 and dependent ONB tests owned by Enterprise team; link shared evidence, not close their AC automatically. Result per mode/level/build, prepare golden/negative sanitized fixtures with agreed wire and schema/source hashes, profile & expected normalized fields outcomes; no credentials/real private topology.

## 10. Этапы, приёмка и отчёты

FWD-00 audit/OpenSpec/version placement; FWD-01 stable ID/durable state; FWD-02 announcement schema/profile/roles; FWD-03 passive publisher/session; FWD-04 security and nonblocking safety; FWD-05 integration/backward compatibility/regression/qualification readiness; FWD-06 handoff/approved release review. Every stage owner confirmation; docs audit only until actual active release gate. Security checks from first runtime part; stage04 complete regression not deferred gate. Submit patch from exact baseline, report, separate detailed Markdown with architecture/state/timing diagrams, separate test results/Allure/JUnit, manual steps ≤15 min and actual commands in message. Long tests automated. No independent FW release bump or production admission; existing roadmap and HIL remain. Never archive before accepted applicable tasks and owner approval. Specific planned stages not versions; if placement overlaps current FWC change, merge additive delta after audit instead of second active release.

## 11. Сохраняемые блокеры

Исторические обе версии Firmware BLOCKERS из original package byte-exact. HW-01..11 (в том числе HW-05 pinout, HW-06 full range/calibration, HW-07/FISH-FW-DEF-001 transient GPIO2, HW-08 independent STOP, HW-09 TLS/reconnect/24h, HW-10 OTA/LittleFS), FISH-FW-DEF-002 recovery crash, DEF-003 intermittent HX711, DEF-004 error3/04d fix pending, CFG-01 template/config, NET-01 firewall/ACL/DNS, FISH-DEF-MQTT-001 server resubscribe, all existing current and newer blockers, existing prototype/acquisition PASS limited. Enterprise Q-01…21, Q/FMEA/hardware profile, physicalActuation=false; old qualification evidence preserved. Historical AT-001…022 and newer records unchanged; source BACKLOG/TEST_MATRIX/HANDOFF available for comparison, actual status in Git authoritative. No physical commands, new admission, OTA deployment, test-only activation or hidden control. No actual current status asserted beyond historical documents.

## 12. Уточнения и предлагаемые решения этапа FWD-00

- Whether current Firmware already has stable opaque ID, durable storage/generation and versioned capability event, and actual FWC-00…06 implementation/approval. Reuse existing if valid; avoid parallel identities/wires. Identity format/entropy, record version, reset/upgrade/rollback and commit prerequisites remain proposals until audit. Unknown/missing store blocks native stable proof, legacy observation remains possible.
- Exact Topic/FullTopic, approved schema/version/fields/lengths and source-binding/session freshness method jointly agreed with Enterprise. No claim Tasmota publisher ID or stored lifetime beyond implemented proof; no active challenge added. Proposed non-retained trigger and coalescing/retry cadence settings, optional heartbeat off; measured approved limits needed. Firmware supports metadata emission, not trust decision.
- Actual build environments, safety/flash/heap budgets, test runner and QA evidence. Existing code/accepted version not available during authoring; HIL and real server compatibility not executed. Gate next steps by owner.

## 13. Нормативные требования и трассировка

SHALL/MUST обязательны. FWD — дополнительный план compatibility; source FWC/FWAT/AT unchanged.

### FWD-R01 — Baseline and contract ownership

Firmware SHALL verify actual repository, approved active FW release, Enterprise 0.17 and prior FWC/FWAT dependencies, contracts, profiles, AT and blockers before implementation. This delta is proposed backlog; only applicable approved stage may proceed. Existing safety/control and hardware evidence remain unchanged.

**Этап:** FWD-00; **AC:** FWD-AC-01; **тесты:** FWD-TC-01, FWD-TC-02. **Связи 0.17:** ONB-01.R01; ONB-01.R02; ONB-01.R03; ONB-07.R02; FISH-TC-ONB-001; FISH-TC-ONB-003; FISH-TC-ONB-005; FISH-TC-ONB-049. **FWC:** FWC-R01; FWC-R07; FWC-TC-01; FWC-TC-18. **AT candidates:** AT-010.

### FWD-R02 — Stable device identity and generation

Native Firmware SHALL expose a persistent opaque device identifier and explicit generation/replacement semantics through the agreed contract. Reboot, reconnect, IP/Topic or OTA change MUST NOT silently change the same identity; reset/replacement or uncertain collision enters review. A claimed ID alone is not trust proof.

**Этап:** FWD-01; **AC:** FWD-AC-02; **тесты:** FWD-TC-03, FWD-TC-04, FWD-TC-05. **Связи 0.17:** ONB-02.R03; ONB-06.R02; ONB-07.R02; ONB-07.R03; FISH-TC-ONB-011; FISH-TC-ONB-012; FISH-TC-ONB-041; FISH-TC-ONB-042; FISH-TC-ONB-050; FISH-TC-ONB-051; FISH-TC-ONB-052. **FWC:** FWC-R01; FWC-TC-01; FWC-TC-02; FWC-TC-17. **AT candidates:** AT-006; AT-013.

### FWD-R03 — Identity durability and fail-closed recovery

Identity SHALL use the actual versioned durable storage with atomic initialization/recovery and bounded writes. Corrupt/missing/incompatible or interrupted identity state is explicit and not silently regenerated as reliable; no disturbance of calibration, plan, safety, config revision or previous persistence guarantees.

**Этап:** FWD-01; **AC:** FWD-AC-03; **тесты:** FWD-TC-06, FWD-TC-07, FWD-TC-08. **Связи 0.17:** ONB-02.R03; ONB-07.R02; ONB-07.R03; ONB-08.R01; FISH-TC-ONB-050; FISH-TC-ONB-052; FISH-TC-ONB-054. **FWC:** FWC-R06; FWC-TC-15; FWC-TC-16; FWC-TC-17; FWC-TC-19. **AT candidates:** AT-008; AT-013; AT-016.

### FWD-R04 — Versioned bounded discovery announcement

Native Firmware SHALL serialize an agreed versioned, bounded, allowlisted announcement containing identity claims, build/schema, board/profile, declared channel/sensor/display/functions and periodic groups/current interval with config/time quality. Unknowns are explicit; no secrets, invented capabilities, or undocumented wire names.

**Этап:** FWD-02; **AC:** FWD-AC-04; **тесты:** FWD-TC-09, FWD-TC-10, FWD-TC-11. **Связи 0.17:** ONB-02.R04; ONB-05.R01; ONB-07.R02; FISH-TC-ONB-013; FISH-TC-ONB-014; FISH-TC-ONB-031; FISH-TC-ONB-032; FISH-TC-ONB-049; FISH-TC-ONB-050. **FWC:** FWC-R01; FWC-R02; FWC-TC-02; FWC-TC-03; FWC-TC-04; FWC-TC-05. **AT candidates:** AT-002; AT-010.

### FWD-R05 — Profile-bound channels and sensor roles

Announcements SHALL describe logical channel IDs/roles from verified profile and actual configuration, not infer feeder count from POWERn. Sonoff candidate is one controller with four channels only as supported; TTGO POWER2 is display. Unknown roles/limits remain unknown, claims do not grant hardware admission or dose facts.

**Этап:** FWD-02; **AC:** FWD-AC-05; **тесты:** FWD-TC-12, FWD-TC-13, FWD-TC-14. **Связи 0.17:** ONB-05.R01; ONB-05.R02; ONB-05.R03; ONB-07.R02; FISH-TC-ONB-031; FISH-TC-ONB-032; FISH-TC-ONB-033; FISH-TC-ONB-034; FISH-TC-ONB-035; FISH-TC-ONB-036. **FWC:** FWC-R01; FWC-R02; FWC-TC-01; FWC-TC-03; FWC-TC-04; FWC-TC-14. **AT candidates:** AT-014; AT-015; AT-016; AT-021.

### FWD-R06 — Passive announcement triggers and delivery

Firmware SHALL publish announcement only after approved MQTT connection ready and meaningful effective capability/config change, with bounded coalescing/retry and non-retained freshness semantics. Optional heartbeat must be explicitly agreed and bounded. No active query, registration command, control/config effect, stale queued replay or announcement-induced flash write.

**Этап:** FWD-03; **AC:** FWD-AC-06; **тесты:** FWD-TC-15, FWD-TC-16, FWD-TC-17. **Связи 0.17:** ONB-02.R01; ONB-02.R02; ONB-05.R03; ONB-07.R01; ONB-07.R02; FISH-TC-ONB-007; FISH-TC-ONB-009; FISH-TC-ONB-010; FISH-TC-ONB-035; FISH-TC-ONB-047; FISH-TC-ONB-049; FISH-TC-ONB-051. **FWC:** FWC-R02; FWC-R05; FWC-TC-05; FWC-TC-11; FWC-TC-12. **AT candidates:** AT-002; AT-007; AT-022.

### FWD-R07 — Session, freshness and replay boundaries

Firmware SHALL expose verified session/boot and time-quality semantics per agreed freshness contract, discard stale announcement frames and separate boot/session/identity generations. Retain flag, TLS, QoS or payload ID alone MUST NOT prove freshness or ownership. Without demonstrable binding/session proof, trusted auto remains blocked.

**Этап:** FWD-03; **AC:** FWD-AC-07; **тесты:** FWD-TC-18, FWD-TC-19, FWD-TC-20. **Связи 0.17:** ONB-02.R02; ONB-02.R03; ONB-04.R01; ONB-06.R02; ONB-07.R02; ONB-07.R03; FISH-TC-ONB-010; FISH-TC-ONB-011; FISH-TC-ONB-024; FISH-TC-ONB-041; FISH-TC-ONB-042; FISH-TC-ONB-050; FISH-TC-ONB-051. **FWC:** FWC-R04; FWC-TC-09; FWC-TC-10; FWC-TC-11. **AT candidates:** AT-007; AT-012; AT-018.

### FWD-R08 — Secure source configuration and read-only discovery

Discovery SHALL use existing approved TLS/CA and exact source route/provisioning; firmware MUST NOT publish credentials, accept onboarding control/config writes, modify broker/ACL/settings, enable outputs or bypass prior admission. Enterprise owns registry, policy, trust and registration. Denied/unknown source stays pending or blocked.

**Этап:** FWD-04; **AC:** FWD-AC-08; **тесты:** FWD-TC-21, FWD-TC-22, FWD-TC-23. **Связи 0.17:** ONB-01.R03; ONB-02.R01; ONB-03.R04; ONB-04.R01; ONB-04.R02; ONB-05.R04; ONB-06.R01; ONB-06.R02; FISH-TC-ONB-006; FISH-TC-ONB-008; FISH-TC-ONB-022; FISH-TC-ONB-024; FISH-TC-ONB-025; FISH-TC-ONB-037; FISH-TC-ONB-038; FISH-TC-ONB-041; FISH-TC-ONB-042. **FWC:** FWC-R03; FWC-R04; FWC-R05; FWC-TC-07; FWC-TC-10; FWC-TC-13; FWC-TC-21. **AT candidates:** AT-009; AT-011; AT-012; AT-017; AT-020.

### FWD-R09 — Nonblocking resources and local safety

Discovery SHALL be a bounded nonblocking reporting path independent of sensor acquisition, STOP/supervisor, relays/OLED, dosing and local plan. Reconnect and publication failures shall not block safety or resume feed; record actual resource budgets, avoid unnecessary flash and verify regressions separately from HIL.

**Этап:** FWD-04; **AC:** FWD-AC-09; **тесты:** FWD-TC-24, FWD-TC-25, FWD-TC-26. **Связи 0.17:** ONB-02.R04; ONB-05.R04; ONB-08.R02; ONB-08.R03; FISH-TC-ONB-014; FISH-TC-ONB-037; FISH-TC-ONB-038; FISH-TC-ONB-055; FISH-TC-ONB-056; FISH-TC-ONB-057; FISH-TC-ONB-058. **FWC:** FWC-R05; FWC-R06; FWC-TC-12; FWC-TC-13; FWC-TC-14; FWC-TC-20; FWC-TC-21. **AT candidates:** AT-001; AT-002; AT-003; AT-004; AT-005; AT-006; AT-007; AT-009; AT-011; AT-014; AT-016; AT-019; AT-020; AT-022.

### FWD-R10 — Backward compatibility and 0.16 independence

Native discovery SHALL be additive and versioned, preserve legacy approved Tasmota and Fish 0.16 telemetry/config semantics, exact bindings and events; unknown schema observe-only, registered routes take precedence. Announcement shall not prove applied/persisted interval or change sampling/retention, plans or prior permissions.

**Этап:** FWD-05; **AC:** FWD-AC-10; **тесты:** FWD-TC-27, FWD-TC-28, FWD-TC-29. **Связи 0.17:** ONB-04.R04; ONB-05.R03; ONB-05.R04; ONB-07.R01; ONB-07.R02; ONB-07.R03; FISH-TC-ONB-029; FISH-TC-ONB-030; FISH-TC-ONB-035; FISH-TC-ONB-037; FISH-TC-ONB-047; FISH-TC-ONB-048; FISH-TC-ONB-049; FISH-TC-ONB-051; FISH-TC-ONB-052. **FWC:** FWC-R01; FWC-R02; FWC-R03; FWC-R04; FWC-R05; FWC-R06; FWC-R07; FWC-TC-05; FWC-TC-08; FWC-TC-18; FWC-TC-22. **AT candidates:** AT-007; AT-017; AT-018.

### FWD-R11 — Shared fixtures, acceptance and handoff

Firmware SHALL deliver shared versioned golden/negative fixtures with source/build/schema hashes, host/build/disposable MQTT/Enterprise evidence separated from physical HIL, actual gap/admission and traceability. 0.17 server tests remain server-owned; no test-only mock proof, no changed hardware status or next release without owner.

**Этап:** FWD-05; **AC:** FWD-AC-11; **тесты:** FWD-TC-30, FWD-TC-31, FWD-TC-32. **Связи 0.17:** ONB-07.R02; ONB-08.R02; ONB-08.R03; ONB-08.R04; FISH-TC-ONB-049; FISH-TC-ONB-050; FISH-TC-ONB-055; FISH-TC-ONB-057; FISH-TC-ONB-058; FISH-TC-ONB-059; FISH-TC-ONB-060. **FWC:** FWC-R07; FWC-TC-18; FWC-TC-19; FWC-TC-20; FWC-TC-21; FWC-TC-22. **AT candidates:** AT-010; AT-018.

