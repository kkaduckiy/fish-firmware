# Spec Delta — fish-fw-enterprise-0170-autotest

## Purpose

Новая capability тестового процесса (FWDA-R01…08), additive к неизменному product FWD и предыдущему FWC/FWAT. 32 FWD-TC, 22 FWD-CMP, 11 FWD-AC сохраняются. No runtime changes/new firmware version or hardware admission. Actual repo reconciliation first.

## ADDED Requirements

### Requirement: FWDA-R01 — Baseline and traceability

Тестовый поток SHALL учитывать актуальные Git revisions, FWD/FWC/FWAT, все AT/HW, 32 FWD cases и 22 CMP; не менять product spec, статус, версию или допуск.

#### Scenario: FWDA-S01 — Audit current baselines
- **GIVEN** Доступны пакеты и актуальные checkout либо явно указано их отсутствие
- **WHEN** Выполняется FWDA-00
- **THEN** Фиксируются exact refs, gaps, dependencies, approved stage; отсутствующая часть BLOCKED, исходные статусы и runtime не меняются

#### Scenario: FWDA-S02 — Trace coverage
- **GIVEN** Есть матрицы FWD и предыдущие FWC/FWAT/AT
- **WHEN** Проверяются ID, execution rows, AC, CMP и связи ONB
- **THEN** Все исходные cases связаны, нет orphan/collision; предыдущие тесты и evidence не заменены

### Requirement: FWDA-R02 — Isolated runner and admission

Runner SHALL по умолчанию запускать только изолированные L0–L4; L5 требует отдельного owner approval и аппаратных gates. Никаких production writes, произвольных команд или автоповышения допуска.

#### Scenario: FWDA-S03 — Default and dry-run
- **GIVEN** Нет аппаратного разрешения, запуск CI/smoke/dry-run
- **WHEN** Runner разрешает только disposable broker/DB/fixtures и проверяет boundaries
- **THEN** L5 BLOCKED, evidence reason, никаких физ. publish/flash/reset, cleanup только test-owned resources

#### Scenario: FWDA-S04 — Wrong target or interruption
- **GIVEN** Чужой адрес/namespace, missing lock или failure
- **WHEN** Runner пытается запустить/продолжить группу
- **THEN** Fail closed без неподтверждённых команд и blind retry; статус/причина, сохранено evidence, только scoped cleanup

### Requirement: FWDA-R03 — Shared fixtures and provenance

Автотесты SHALL проверять реальный serializer/parser где доступен и версионированный fixture set; различать L0–L5, source verified, observed и synthetic. Exact wire согласуется в FWD-00.

#### Scenario: FWDA-S05 — Golden and negative fixtures
- **GIVEN** Approved schema/role/profile, known/unknown payloads
- **WHEN** Оба адаптера проверяют shared expected outputs
- **THEN** Корректные типы, роли, units/quality и provenance, отсутствие secrets; synthetic не real device

#### Scenario: FWDA-S06 — Unavailable dependency
- **GIVEN** Нет actual host module/target/Enterprise или реального native publisher
- **WHEN** Проверка проходит на fixture/build
- **THEN** PASS только соответствующего уровня; обязательный отсутствующий уровень BLOCKED, нет fake full PASS

### Requirement: FWDA-R04 — Identity and durable recovery

Suite SHALL проверять FWD-TC-03…08 реальными доступными модулями и controlled fault/time; подтверждать стабильность ID, no-op writes, atomic recovery и сохранность старых данных.

#### Scenario: FWDA-S07 — Identity lifecycle
- **GIVEN** Сохранённый approved identity и моделируемый новый boot/session/IP
- **WHEN** Тест повторяет init/reconnect/reset/replacement на disposable records
- **THEN** Стабильный ID там, где допустимо; конфликт/review либо явное unavailable; никаких inherited rights

#### Scenario: FWDA-S08 — Fault and rollback
- **GIVEN** Old/new/invalid records, fault injector
- **WHEN** Прерывается write/migration и выполняется reload
- **THEN** Last valid identity либо fail closed, no false persistence, plan/calibration/safety unchanged; HIL отдельно

### Requirement: FWDA-R05 — Transport, security and safety

Suite SHALL доказать FWD-TC-14…26 с positive controls, actual TLS ACL, bounded scheduler/session, no prohibited MQTT writes/state effects и independent prior safety. HIL отдельно BLOCKED.

#### Scenario: FWDA-S09 — Fresh proof and no commands
- **GIVEN** Disposable broker, approved exact slot and invalid/replayed/foreign inputs
- **WHEN** Проверяются ready/change/no-op, reconnect, revoked and unknown proofs
- **THEN** Bounded report, denied route/unknown trust, no stale auto; positive delivery, no unintended commands or queue writes

#### Scenario: FWDA-S10 — Host scheduling and build
- **GIVEN** Actual host modules, fake clock and confirmed build env
- **WHEN** Проверяется wrap, STOP/plan/acquisition and resource budgets
- **THEN** Сохранены existing safety invariants and counters, exact build evidence recorded; никакого physical PASS от host/build

### Requirement: FWDA-R06 — Cross-service and backward compatibility

Suite SHALL покрывать FWD-TC-27…30, actual Enterprise 0.17 where available и 0.16 regression; проверять shared source and registration observation only без присвоения server-only acceptance.

#### Scenario: FWDA-S11 — Onboarding actual server
- **GIVEN** Actual isolated E17 or labelled fixture, allowed and denied routes
- **WHEN** Прогоняются FWDA-INT scenarios и сравниваются records/traces
- **THEN** One scoped candidate/controller, correct role/unknown, policy/review, no command/permission change; actual L4 not passed on mock

#### Scenario: FWDA-S12 — Independent telemetry
- **GIVEN** Discovery event, ordinary periodic T, server S and retention, old FWC readback
- **WHEN** Проверяется existing collector и typed path в disposable only
- **THEN** No inferred ACK/PERSISTED, expected T only verified per prior contract, S/retention no command, 0.16 regressions separate

### Requirement: FWDA-R07 — Automated long and resource tests

Suite SHALL автоматизировать repeat/burst, baseline ≥30min, agreed ≥5min burst и 24h soak; фиксировать реальные durations, approved budgets and metrics. Partial runs cannot be full PASS.

#### Scenario: FWDA-S13 — Baseline and stress
- **GIVEN** Agreed workload and budget measured before run
- **WHEN** Automated baseline and burst/reconnect load executes
- **THEN** Actual rate/queue/heap/latency/write counters and failure reasons; no survival inference for missing targets or unmeasured safety

#### Scenario: FWDA-S14 — Interrupted soak
- **GIVEN** 24h job timeout/restart or unavailable target
- **WHEN** Reporter finalizes incomplete run
- **THEN** Elapsed duration truthful, FAIL/BLOCKED/NOT_RUN as appropriate, no substitute fake time or physical PASS

### Requirement: FWDA-R08 — Evidence and review

Flow SHALL сохранять все historical results, exact per-level/profile/build artifacts/status, JUnit/Allure, detailed step handoff and blockers; no auto release or next stage without owner acceptance.

#### Scenario: FWDA-S15 — Honest evidence
- **GIVEN** PASS L1 and L5 BLOCKED, mixed FAIL/absent dependency
- **WHEN** Reporter forms acceptance and compatibility evidence
- **THEN** Actual level results separately, no overall hardware approval, open P0 stops, original evidence preserved

#### Scenario: FWDA-S16 — Stage handoff
- **GIVEN** Applicable approved tests completed or gaps documented
- **WHEN** Codex submits patch/report/diagram description/tests and ≤15min manual steps plus exact commands
- **THEN** Wait for explicit owner approval; no fabricated results, no close blockers or automatic release

