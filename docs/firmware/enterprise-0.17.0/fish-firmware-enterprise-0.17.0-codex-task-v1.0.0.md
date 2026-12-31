# Задание Codex — Fish Firmware for Enterprise 0.17.0 (FWD-CODEX-0170 v1.0.0)

**Работа в Fish → Firmware [chat].** Дата 26.12.2026. Выполни дополнительный OpenSpec change fw-enterprise-0170-discovery после сверки действующего проекта. Начни только с FWD-00, остановись после отчёта. Все аппаратные блокеры оставить. Версия Fish Firmware независима от Enterprise 0.17.0; не менять Tasmota upstream version, не пропускать активный release. Новый runtime scope только после согласованной stage и принятых зависимостей.

## 1. Вход и аудит

- Прочитай actual AGENTS.md включая вложенные, пользовательские правила Git, текущий FW repo/HEAD/dirty/VERSION и Tasmota/PlatformIO, current state, OpenSpec, roadmap/workflow, обе версии BLOCKERS, AT BACKLOG/TEST_MATRIX/HANDOFF. Сохрани незакоммиченные правки и историю; отдельный worktree/branch при необходимости, no reset/clean/force push без разрешения. Если active stage несовместим, дополнительные requirements остаются backlog; не переключай самовольно.
- Проверь архив из распакованного корня: python3 tools/validate-package.py (Windows python). Изучи TZ, proposal/design/spec/tasks, compatibility/acceptance/test/trace CSV, roadmap, autotest handoff. Сверь исходные Enterprise 0.17.0 OpenSpec v1.0.0, firmware-handoff, 0.16 FWC and Firmware autotest package immutable. Исторический docs.12 (0.5.0 stage06c, 19 HX711 host suites PASS, actual ESP8266/HIL pending) — reference, не текущий baseline. Проверить actual contract/approved profile/limits rather than reconstruct guess.
- Этап 00: audit actual FWC-00…06 and FWAT status/dependency, existing stable ID/store/revision/generation, native lifecycle/driver ID/telemetry schema, actual FullTopic/TLS/ACL/ready hooks and trusted freshness, profile roles, memory/flash/timing, test runner and actual server. Утвердить ADR предложенных names, wire schema and placement jointly with Enterprise (ONB-07.R02); don't invent production topic. Stable ID and secure source proof distinct; no second protocol or second active release. Use existing data if sufficient, add only necessary missing pieces; any unknown stays gap/BLOCKED. Docs-only on 00 and no active commands/hardware test.
- Актуализируй тестовую/нормативную traceability (11 FWD requirements/11 AC/32 TC and 22 CMP) additively, not replace existing FWC/FWAT/AT. OpenSpec strict all and current legacy gates, no status from docs treated runtime. Original HW-01..11/DEF-001..004/CFG-01/NET-01/FISH-DEF-MQTT-001 and Enterprise Q/FMEA retained, current newer blockers too. Historical source and exact blocker snapshots not written over current.

## 2. Что должно быть реализовано

1. **Стабильный идентификатор устройства:** reuse approved existing persistent opaque ID, otherwise controlled initialization/provision once, atomic durable identity with generation/reset/replacement semantics per actual store. Reboot/reconnect/IP/name or supported update does not recreate. Corrupt/missing identity after prior initialization -> unavailable/review, not new trusted ID. No flash write per announcement or session, preserve calibration/safety/plan/other config. If durable dependency not accepted, host model only and native proof BLOCKED.
2. **Версионированный информационный отчёт:** approved schema and exact route after audit/contract with Enterprise, bounded type/field allowlist. Identity claim, firmware build/model/board/SoC, channel roles, sensors/display, supported functions and effective periodic groups interval/config/time quality, boot/session ref. Missing fields unknown not guessed. Never emit secrets or full status network dump. TTGO POWER1 LED test relay, POWER2 OLED; Sonoff one controller, four roles only actual verified profile, hardware unknown. No capability implies physical admission. No new firmware query/registration command from server.
3. **Пассивная отправка:** existing MQTT ready connection and meaningful committed metadata change (not no-op/per-sensor), nonblocking and non-retained agreed delivery, bounded coalescing/retry, current snapshot after reconnect instead of stale pending queue; optional heartbeat off until approved; no change existing TelePeriod/FullTopic/credentials. Boot/session/generation distinct, time quality/expiry proof agreed. Topic/claimed ID/TLS/PUBACK/retain do not alone prove trust/freshness. Enterprise decides auto only verified exclusive binding or explicitly approved native proof and fresh session; no unsupported new challenge/ACK.
4. **Безопасность и совместимость:** existing 0.16 MON-07/11/12/FWC unaffected; discovery not periodic cadence/T or remote readback/persisted ACK, not sampling/retention. Legacy standard Tasmota remains passive without update. Registry/RBAC/assign/batch/monitoring mapping/audit/notify are server-only. No configuration writes, credential change, OTA, relay starts, plan or safety/STOP side effects caused by discovery. Existing authorized paths unchanged, no new admission. Actual auth/TLS/ACL exact only, disposal tests. Unknown/version/ID collisions pending or blocked. Protect HX acquisition/OLED/supervisor, measured budget, don't starve STOP. Preserve real motor/LED stand conditions and existing gates; no repeated warning if unchanged.

## 3. Этапы работ (после каждого — остановка)

| Stage | Output / minimum verification | Cases |
|---|---|---|
| FWD-00 | Audit, actual baseline/approved dependency, ADR wire/profile/identity policy, additive OpenSpec and matrix, no runtime | 01–02 |
| FWD-01 | Identity/storage, migration/recovery/fault/no-op writes, no actual reset/HIL by default | 03–08 |
| FWD-02 | Serializer/version/metadata profile, role/unknown/privacy, native and legacy fixtures | 09–14 |
| FWD-03 | Passive connection/effective change, bounded session/reconnect/expiry, no replay, TLS tests | 15–20 |
| FWD-04 | Security, no prohibited MQTT side effect, host/safety/PIO/build/resource regressions; HIL blocked | 21–26 |
| FWD-05 | Legacy/FWC regression + actual disposable Enterprise if available, shared fixtures and evidence; real HIL gate | 27–32 |
| FWD-06 | Final regression and handoff, actual stage acceptance, unresolved dependencies and hardware unchanged | All 32 |

Full tasks in OpenSpec. Suggested actual placement: FW 0.8.0 MQTT, FW 0.10.0 Persistence where needed, FW 0.12.0 Qualification; do not jump current stages, audit actual versions and any earlier approved implementation. No automatic new FW release. Without agreed wire or approved storage path use host/fixture tests as separately labelled, no real compatibility claim. Security checks required from first implementation, not postponed to 04.

## 4. Тестирование

Use actual sources and existing tooling, no second copied implementation in test. C++ host/UBSan, fake clock/store fault, approved target PIO build with ELF/bin SHA, map/size, exact config/environment. Disposable MQTT TLS/ACL with isolated broker, test namespace/creds and real client as available; no production broker or real board without separate authorisation. Golden/negative fixtures and versioned manifest shared with Enterprise. Host/fixture/L2 compile/L3 MQTT/L4 actual Enterprise (or BLOCKED if missing)/L5 separate. Test identity/reboot/restore/reset/clone, schema/role/privacy, ready/no-op/effective change and session/reconnect/old clock/retain/expiry, ACL negative + positive controls, no new commands/side effects, FWC 0.16 independent cadence/readback/persistence and server registration without writes. Real device build/profile/heap/flash/pinout/STOP latency requires separate actual evidence; HIL-only TC-26 and TC-32 BLOCKED, mixed HIL subcases remain blocked. Never close FW or Enterprise HW blockers. Verify earlier tests and current AT status; add links, no duplicate IDs. Test suites long/24h/repeated cycles automated via Firmware [autotest], not manual; runner gates lock/opt-in, no default HIL. Actual budget approved before test, save metrics heap/cycle/queue/flash/boot/reset/latency, baseline/worst approved cadence. Do not claim actual Enterprise integration from mock; server-only ONB RBAC/UI/registration and audit remain owner's tests. Every result exact runId/build/config/fixture source/seed/level, PASS/FAIL/BLOCKED/NOT_RUN/SKIP/N/A and reason, JUnit/Allure, sanitized trace, no fake success or hidden failures. P0 safety/security failure stops stage. Old statuses/evidence remain unchanged.

## 5. Команды, среда и развёртывание

Все реальные команды приводи непосредственно в итоговом сообщении этапа, с точными paths/expected results: check base and apply patch, activate approved environment, build host/PIO, tests, OpenSpec validate, disposable broker/Enterprise launch (only if actual available), status/output paths and safe cleanup. No production changes, physical flash/reboot/config commands until explicitly approved separately. Never invent scripts or service names; use existing task runner. Examples for audit (not executed tests here):

```bash
git status --short
git branch --show-current
git rev-parse HEAD
OPENSPEC_TELEMETRY=0 DO_NOT_TRACK=1 OPENSPEC_NO_UPDATE_CHECK=1 openspec validate --all --strict
python3 -m platformio --version
```

On Windows use PowerShell with approved environment and verified Python CLI; e.g., python -m platformio --version when pio not in PATH (audit installed environment first). Candidate historical env fish-esp8266-ttgo-t12; only if actual platformio.ini confirms, actual command python3 -m platformio run -e fish-esp8266-ttgo-t12 or python -m platformio run -e fish-esp8266-ttgo-t12. Never imply built or flashed without result. Disable OpenSpec telemetry/update request per actual tool support; no external transfer project. Test broker/Enterprise separate compose project/env/ports/volumes and scope. No destructive cleanup or unrelated container stop, no secrets in stdout/logs/fixtures. If actual dependency unavailable, report rather than invented result.

## 6. Сдача этапа и инструкция проверки

- Patch fish-fw-enterprise-0.17.0-fwd-XX.patch, exact base/candidate and git apply --check in separate copy, checksum, release-independent changes. No credentials, binary with secret or generated logs in patch.
- Report fish-fw-enterprise-0.17.0-fwd-XX-report.md: objective, actual changes/files, chosen decisions/gaps, exact commands and tests with results, hardware before/after unchanged, rollback, stage status and next prerequisites.
- Separate detailed Markdown fish-fw-enterprise-0.17.0-fwd-XX-description.md with architecture, state and timing/sequence diagrams (Mermaid), same detail as explained in chat. Separate test result files JUnit/Allure, metrics/evidence/run manifest, exact commit/bin SHA/profile/provenance, failure logs sanitized. Don't overwrite previous artifacts.
- Detailed manual-check.md: exact steps and expected results, one positive and one negative test, no >15 min total for stage. User can check OpenSpec/patch/fast smoke and saved longer metrics; long tests not manual. If unavailable physical or server, mark BLOCKED and explain. No new HIL approval in manual checklist. Per stage: 00 baseline+ID validation; 01 model/no-op persistence; 02 golden/negative report; 03 duplicate/reconnect test trace; 04 no-side-effect host/target results; 05 actual server vs fixture; 06 full reports/matrix. Provide commands in message, exact rollback/cleanup route. Do not require hardware power/reflash or long waits without separate gate.
- Final FWD-06: compatibility evidence matrix per exact profile/build, negotiated wire and shared sanitized fixtures manifest and repro sent to Enterprise 0.17 and Firmware [autotest], all FWC/FWAT/AT statuses and hardware blockers kept; no unapproved new release, do not archive before applicable user acceptance. Next stage only on explicit owner confirmation.

## 7. Старт

Начни с FWD-00, audit and docs patch only. Не изменяй рабочую прошивку или физическое оборудование на этом этапе. После отчёта остановись. Не продолжай FWD-01 без подтверждения.
