# FWDA-CODEX-0170 — задание Codex (Firmware [autotest])

Версия задания: 1.0.0, 26.12.2026. **PROPOSED / NOT_STARTED**. Исполнять только поэтапно. Целевой продукт: Fish Firmware × Fish Enterprise 0.17.0 Device Discovery & Onboarding. Версия Firmware независимая. В работе не снимать аппаратные блокеры, не менять runtime прошивки/Enterprise без отдельной задачи и не менять действующие результаты.

## 1. Цель и исходные материалы

Разработать воспроизводимый автоматизированный процесс проверки совместимости на уровнях от schema/fixture до реального программного стека. Покрыть весь неизменный исходный product FWD (11 R, 11 AC, 32 TC, 22 CMP), расширить действующий тестовый процесс, сохранив предыдущую матрицу 0.16.0 (FWC-R01…07, FWC-TC-01…22, CMP-01…17, FWAT 65 execution rows/6 INT, AT-001…022 и текущие более новые тесты). Исходный пакет Firmware 0.17 находится в reference/packages, включает три предыдущих ZIP; выбранные документы доступны отдельно byte-exact. Проверить manifest, SHA256SUMS, actual Git. Действующий репозиторий и актуальная утверждённая версия имеют приоритет. Наличие пакета не означает наличие исходников или завершённой реализации; нельзя перескакивать действующий релиз.

Открыть actual Fish Firmware repo. Проверить root и nested AGENTS.md, текущую ветку/HEAD/worktree, release roadmap, actual test runner, toolchain/C++ host/PlatformIO, existing pytest/JUnit/Allure, контейнеры, test namespaces, FWD-00 contract ADR и зависимые стадии FWD, состояние FWC/FWAT, actual Enterprise checkout и принятый release. Не создавать альтернативную production реализацию для тестов; при отсутствии approved wire или runtime честно ограничиться статической работой/fixtures и отметить обязательные зависимые проверки BLOCKED. Не дублировать существующие тесты; переиспользовать harness, link IDs, добавить точечные assertions. Продолжить ранее действующий реестр, не пересоздавать evidence. FWDA-00 — audit and docs only, не реализация runtime.

## 2. Обязательные ограничения

- Тестируется **только** согласованный контракт с FWD-00: не изобретать topic, schema field, retained policy, cadence, QoS, auth enrollment/ACK or extra command. Семантические имена FWD — иллюстрации; exact wire и допустимые limits подтверждаются в реальном репозитории. Отсутствие договорённости — BLOCKED for actual contract verification.
- Enterprise решает source ownership/freshness/policy; stable ID, MAC/IP, payload claims, TLS success, non-retain, QoS/PUBACK сами по себе не доказательство владения/свежести. Проверять отдельно ACL/route, approved exclusive binding or explicitly approved enrollment proof и fresh session. Shared/unknown/conflict cannot trusted-auto, explicit review. No new active challenge/query.
- Native и legacy: отсутствие native отчёта не ломает approved legacy STATE/SENSOR/INFO/LWT. TTGO T12 ESP8266 v1.4 POWER1 LED/test actuator, POWER2 OLED, HX711 quality/raw vs calibrated; Sonoff 4CH PRO one controller/4 logical only with actual confirmed supported profile; unknown ESP32/ESP8266 unknown. Metadata not electrical capability qualification.
- Ни одна операция discovery/registration не включает relay, plan, STOP, readback/config, OTA, reboot, credential/ACL changes or new permissions. Existing authorized FWC typed path only in prior approved isolated test; not new discovery route. STOP/safety/autonomous plan unchanged. No hidden control, active diagnostics, broad wildcard or network scan.
- Production broker/server/DB, actual physical devices, configured farm, credentials запрещены для automated suite. Даже при успешном software suite no new admission. Test-only simulated outputs. No actual reset, flash, OTA, power cut, stop command or motor operation by this task. Никаких изменений стенда в ручных инструкциях; текущий LED prototype не повторно предупреждать без изменения стенда.
- Сохранить current HW-01…11, FISH-FW-DEF-001…004, FISH-DEF-MQTT-001, CFG-01, NET-01, Q-01…21, FMEA/profile and all newer blockers. Historical prototype/acquisition PASS limited; current actual statuses verified not overwritten. HIL TC26/32 and mixed L5 remain BLOCKED. No close of existing blocker on simulated/partial result. P0 safety/security failure stops stage, owner informed; don't weaken oracle.
- PlatformIO actual compile only, no upload. No version bump, automatic archive or new active release. Separate approval after every stage.

## 3. Архитектура runner и тестовые данные

Применить дизайн OpenSpec `fw-enterprise-0170-autotest`, диаграммы и матрицы в каталоге задания. Runner default software-only: preflight checks actual environment, explicit test-owned namespace, disposable broker TLS verified CA/host, exact allowlisted topics/principal, separate ports/project/db/volumes and resource labels. Reject any unrecognized/production endpoints; do not key only on hostname. Validate test run config and lock, bounded wait/timeout, seed, positive control, capture scope. Cleanup exclusively owned resources; retain artifacts before cleanup. On failure/interruption abort/fail closed, do not retry an uncertain operation or send recovery commands.

```mermaid
stateDiagram-v2
 [*] --> Preflight
 Preflight --> Blocked: missing prerequisite / unsafe scope
 Preflight --> SoftwareRun: allowed isolated L0-L4
 Preflight --> Blocked: L5 requested without gate
 SoftwareRun --> Evidence: complete
 SoftwareRun --> Evidence: failure or partial interruption
 Blocked --> Evidence: reason
 Evidence --> OwnerReview
 OwnerReview --> [*]
```

HIL adapter may be designed/dry-run only; physical execution requires separate written owner authorization, exact approved board/profile/build/source/bin SHA, existing qualification and safety gates, isolation/lock/safe window, independent measurement instrumentation, test-specific scope and actual operator. Here no gate granted, even if adapter available. Dry-run refusal test does not execute HIL.

Fixtures (paths from actual repo; example convention only): a versioned manifest, schema version/hash and approved route, expected normalization/action, provenance classification (OBSERVED_LOG / SOURCE_VERIFIED / SYNTHETIC / ACTUAL_SOFTWARE / ACTUAL_HIL as repo allows), actual build if proven, profile, exact field types/units/quality, privacy flag, sample SHA, positive and negative variants. Redact network, secrets, device-specific personal topology; use seeded synthetic credentials canaries only. Approved observed logs preserve source evidence and sanitization. Don't claim fixture provenance as actual software or actual physical. Golden may be generated from actual serializer and versioned, compare with Enterprise decoder using shared exact expected values. Test-only parser comparison must not replace real product decoder.

Execution matrix 77 rows: L0 static contract, L1 actual host modules, L2 actual target build, L3 actual isolated TLS broker, L4 actual disposable Enterprise server, L5 physical BLOCKED. Every software row initially NOT_RUN; if runtime dependency absent -> BLOCKED with reason, separate lower-level tests allowed. Do not mix levels; actual broker with fixture only proves broker/fixture evidence, L4 with actual server and synthetic publisher proves server behavior only, actual native source missing remains gap. L2 cannot prove runtime; model-only not actual L1. TC26/32 HIL only, no fake alternate PASS.

## 4. Обязательные suites

Использовать test-matrix.csv (exact original Given/When/Then), execution-matrix.csv (concrete level assertions/preconditions) и acceptance/CMP/integration links. Detailed test scripts must assert relevant counters and negative controls, not only exit code or presence of logs.

1. **Identity/store** (TC03…08): approved persistent ID and generation, repeating cold/warm reload in host fixture, reconnect/IP/rename, first init exactly once; record write-count and bytes. Fault before/during/after commit, bad CRC, old/new/unknown schema/rollback; verify last valid or explicit unavailable/review, not fresh trusted ID or fake PERSISTED. Old plan/calibration/config/safety unaffected. Clone/reset/replacement modeled only; actual physical store, OTA/reset/power-loss separately blocked.
2. **Schema/profiles** (TC09…14): versioned golden/negative fixtures, actual serializer, bounded malformed and fuzz seeds, supported/unknown profile, canary privacy, maximum approved payload. TTGO OLED not feeder and HX711 raw/quality distinction; Sonoff only confirmed four logical; no guess roles/count or calibration. Profile drift updates observed only, no mutation binding/admission. Build target verified from actual platformio.ini, collect toolchain, size/map/ELF/bin hash; no flash.
3. **Transport/lifecycle** (TC15…20): real isolated TLS ready, exact allowed route, non-retained if approved, effective change and no-op, duplicate ready, coalescing, fresh snapshot after disconnect, retry/backoff queue bound, no repeated flash writes. Boot/session distinct from stable ID, old frame and retained/LWT/replay/clock unknown -> nontrusted. Optional heartbeat if actually approved distinct from periodic; no discovery-originated diagnostic request. Compare captured time, class, counts and old telemetry.
4. **Security** (TC20…23): exclusive source binding positive control, shared/foreign/revoked/clone/unknown negative; validate actual ACL (including wrong CA/hostname and exact route) and proof at server separately. Assert no leakage, no credential fallback or broad permission, no device config/control command or plan/OTA/relay change, no outbox or hidden publish. Onboarding scopes and automatic mode revalidate current policy/source proof. Allow synthetic invalid payload only to isolated fixture; no real target. Positive capture control ensures absence-of-command observable.
5. **Safety/resources** (TC24…26): real host supervisor/scheduler with fake monotonic timer wrap, acquisition/STOP/plan/HX711/OLED and controlled interleaving, compare baseline event counts, no unsafe relay/dose state. Build actual supported env with map/size/flags; run bounded actual software load and record min/max/time trend, queue, writes, CPU/heap/latency where available, drops, reboot/watchdog, errors. Do not infer measured physical STOP latency or GPIO safety from host/compile. HIL TC26/32 BLOCKED.
6. **Actual Enterprise and old telemetry** (TC27…30, FWDA-INT-01…09 plus L4 rows from earlier suites): actual isolated E17 server/DB/broker with approved scopes. Legacy passive discovery, native role/identity golden, MANUAL unchanged, DISCOVER_CONFIRM candidate, trusted eligible only with proof, audit candidate/registration scope/reconnect/clone/reset/rename/archive, one controller, no new permission or inherited plans, monitoring mapping unchanged. Compare before/after actual shell/API/DB/outbox and broker captures. Shared evidence to Enterprise owner; server-only UI/RBAC/full ONB criteria not closed by this task. For missing actual checkout, mark L4 blocked, do not implement a fake backend to claim PASS. E16 baseline regression separately; also E17 existing collector behavior. Reuse 0.16 22 FWC and 65 FWAT execution rows, existing AT as applicable, independent T (device period), S (sampling), retention, desired/reported/observed and correlated ACK/PERSISTED. Discovery events not counted as periodic coverage and never change expected T. Existing typed path only as authorized previous test in disposable environment, no new commands from discovery. If old baseline missing flag separately, prior evidence remains unchanged.
7. **Evidence/review** (TC31/32): validate matrix/report completeness, negative gate checks, missing dependency and partial/failed-run propagation, report actual state per level and exact profile/build. Check all blockers and results before/after.

### 4.1 Длительные автоматизированные тесты

В отдельные suites/CI jobs: ≥30 min baseline at approved stable cadence, ≥5 min discovery burst, controlled reconnect cycles and ≥24h software wall-clock soak. Server integration synthetic workload target per agreed Enterprise package: 100 controllers, 400 logical channels, 4000 operations/day model, 2 periodic msg/min/controller; distinguish estimated operation schedule, actual delivered and accepted event counts, synthetic only. No fabricated real feeder workloads. Record duration, phase, actual rate, p95, queue/CPU/RAM/disk, current dropped/coalesced, reconnect counts, invalid messages, source labels, control side effects. Establish approved budgets from actual target and contract before run; no new arbitrary physical limits. 24h run not substitute with accelerated fake clock or short smoke; incomplete evidence explicitly FAIL/BLOCKED/NOT_RUN with reason. For device actual heap/wear/pulse/timing/physical soak L5 remains separate BLOCKED. Keep repeated retries as separate evidence, not hide flakes. No manual wait for these tests; owner receives actual artifact paths and commands for scheduling. Standard CI default excludes HIL/long jobs unless explicit software suite requested.

## 5. Этапы работ

| Этап | Результат | Основные строки |
|---|---|---|
| FWDA-00 | Audit, additive OpenSpec, exact dependencies/coverage and plan | FWD-TC-01/02 |
| FWDA-01 | Runner gates, golden/negative schema/role/profile/privacy | TC09…13 L0–L2 |
| FWDA-02 | Identity/durable store/host fault/target build | TC03…08 L1/L2 |
| FWDA-03 | TLS/ACL lifecycle, reconnect, trust, no prohibited writes | TC14…23 L0–L3, TC03/05 L3 |
| FWDA-04 | Safety regression, real build/resources, long suites | TC24/25 software; applicable L5 blocked |
| FWDA-05 | Actual E17/E16 integration, backward compatibility, previous regressions | TC27…30 plus L4 rows, INT-01…09 |
| FWDA-06 | Final evidence/traceability, handoff | TC31, TC32 BLOCKED, all applicable regressions |

OpenSpec tasks and exact execution stage in CSV authoritative planned. Test stage dependency on actual approved product stage stricter than stage order; if required runtime missing do not rush implementation or mark PASS. Every stage owner confirmation. Stage00 audits full plans before runtime changes.

## 6. Команды, отчётность и критерии приёмки

На FWDA-00 discovery commands (examples only; do not claim executed in package):

```bash
git status --short
git branch --show-current
git rev-parse HEAD
OPENSPEC_TELEMETRY=0 DO_NOT_TRACK=1 OPENSPEC_NO_UPDATE_CHECK=1 openspec validate --all --strict
python3 -m platformio --version
```

Windows: PowerShell, `python -m platformio --version` if approved interpreter installed; don't assume pio in PATH. Candidate env `fish-esp8266-ttgo-t12` only if actual platformio.ini verifies exact environment, `python3 -m platformio run -e fish-esp8266-ttgo-t12` or platform-appropriate Python; never add upload target. Use actual existing test commands and CI profiles. No invented services/scripts. For disposable stack use verified real Compose name/env/ports separate from live, preflight and scoped safe cleanup. Git rules from current AGENTS. No destructive changes to local worktree, no push without permission.

Each stage deliver:
- `fish-fw-enterprise-0.17.0-fwda-XX.patch`, actual baseline commit, git apply --check in separate copy, SHA-256; no credentials/binary sensitive files. Only scope of tests/specs; runtime issue filed to owner, not silently fixed.
- `fish-fw-enterprise-0.17.0-fwda-XX-report.md`: changes, choices, actual dependency status, limits/metrics, exact commands (also in message), test/coverage results, risk/defects, blocker comparison, rollback and next gate.
- Separate `fish-fw-enterprise-0.17.0-fwda-XX-description.md`: detailed description plus architecture, state and time/sequence diagrams in Mermaid, same details as in conversation. Separate test result files: JUnit/Allure, logs/metrics, fixture/run manifests/hash, actual output; no synthetic evidence as real.
- Detailed manual-check.md step-by-step ≤15 min per stage: apply/check patch, exact read-only/safe smoke commands, expected outputs, one positive and one negative assertion, proof paths, rollback/cleanup. Examples audit→ID/strict; 01→golden/oversize; 02→store fault/no-op; 03→allowed/denied TLS/discovery trace; 04→fast safety and saved long-run metrics; 05→actual server vs fixture; 06→evidence and gate audit. Long tests scheduled automatically not manual. If software dependency missing, explain.
- Result manifest per execution ID plus profile/env/build: run ID, exact commit and binary SHA/map/flags as applicable, artifact hashes, input fixture/schema/provenance, tool versions, seed, timestamps elapsed/phase, expected/observed, result status and reason, sanitized trace, links Allure/JUnit, actual scope. Preserve previous result/history. For negative no-publish record positive capture control and actual before/after state assertions.
- Distinguish PASS/FAIL/BLOCKED/NOT_RUN/SKIP/N/A (owner-approved scope and reason); no fake overall compatibility. AC/CMP evidence only applicable actual layer; physical admission unchanged; no close HW. If server absent not full L4. P0 stops, preserve failure and exact reproduction; no advance/release/archive. Hand off mapped evidence to Firmware [chat] and Enterprise with unresolved dependencies marked.

## 7. Финальный gate

All 32 product cases mapped, 77 execution rows and 9 integration scenarios delivered/actual statuses reported; no orphan/dup, previous FWC/FWAT/AT preserved and actual registry reconciled, strict validation passes. All applicable approved software checks run or explicit gaps with owner decision. HIL-only and mixed L5 BLOCKED, no new admission. Confirm exact compatible build/profile and level with evidence, not claim blanket compatibility. Actual FW/Enterprise versions preserved. No transition to next release or closing change without explicit owner approval.

**Сначала FWDA-00.** Не начинать FWDA-01 до подтверждения. 
