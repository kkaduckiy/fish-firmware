# Tasks — Firmware discovery for Enterprise 0.17.0

**Status IN REVIEW.** FWD substage gates only; no new firmware version. One approved active FW release, prior FWC/FWAT/AT unchanged. Model evidence only in docs/firmware/FWD-01.md, HIL-only FWD-TC-26/32 BLOCKED. No physical commands/OTA/config admission. After each stage: known baseline patch, report, separate detailed diagram Markdown, separate actual test results, manual steps ≤15 min and exact commands directly in message. Stop for owner confirmation before next stage. See docs/firmware/enterprise-0.17.0.

**FWD-01 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** G0 принят с ограничениями, G1 утверждён по варианту A. Проверена только модель на хосте. Долговечное хранилище и сборка платы BLOCKED. Пределы приёмки сохранены.

**FWD-02 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Пройдены проверки синтетической схемы и профилей на хосте. Реальный сериализатор и сборка BLOCKED.

**FWD-03 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Пройдена хост-модель жизненного цикла. Реальный издатель Native и FWD-AC-06/07 открыты.

**FWD-04 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Хост-регрессия безопасности подтверждена. Реальная интеграция, ресурсы платы, FWD-AC-08/09 остаются открытыми.

**FWD-05 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Пройдены хост-проверки совместимости и реальная регрессия Legacy на изолированном брокере. Native, hardware и FWD-AC-10/11 открыты.

**FWD-06 · REVIEW.** Регрессия модели и сводная передача доказательств. Реальная сборка, плата и аппаратный допуск остаются открытыми.

## 0. FWD-00 — Audit and OpenSpec (FWD-R01; TC-01/02)
- [x] 0.1 Audit actual AGENTS/workflow/Git/version/Tasmota/PlatformIO/active release and current FWC implementation/dependency, HW/DEF/CFG/NET, AT tests, previous stage evidence.
- [x] 0.2 Verify Enterprise 0.17 handoff and 0.16 invariant; actual transport/FullTopic/approved schema/source binding, stable ID or storage, boot/session/clock, role/capability and persistence, actual limits and resource budgets. No assumption native contract implemented.
- [x] 0.3 ADR: actual independent release placement, reuse/merge with actual active deltas, exact fields/version/routes/identity reset and recovery semantics/feature gating, secure source proof and fixture plan. Document missing dependency as BLOCKED, no runtime. Additive OpenSpec and trace matrices, preserve earlier statuses.
- [x] 0.4 Strict CLI and actual repo validation, docs-only patch/report/manual check and commands. Stop for acceptance; runtime after active stage authorization.

## 1. FWD-01 — Stable device ID and durable identity (FWD-R02/03; TC-03…08)
- [ ] 1.1 Reuse approved persistent opaque ID; if absent agreed one-time provisioning/migration, generation and factory reset/replacement review, no new trusted ID for corrupt state. Stable per reboot/reconnect/IP/normal OTA and compatible rollback.
- [ ] 1.2 Actual approved storage and integrity/atomic commit, recovery and no-op/wear, protect other plan/calibration/safety/config. If storage dependency not accepted, host/model fixtures only, durable path BLOCKED.
- [ ] 1.3 Host/fault/identity and actual build where available; board/HIL proof separate; no active real reset/flash. Stop.

## 2. FWD-02 — Versioned report/profile and roles (FWD-R04/05; TC-09…14)
- [ ] 2.1 Agree wire/schema/version and bounded allowlisted serializer, no secrets, unknown explicit, actual build/profile and groups/period metadata, privacy and resource limits. Reuse existing FWC event only if compatible.
- [ ] 2.2 Actual supported logical channel IDs/roles, Sonoff 1 controller with 4 only when confirmed, TTGO POWER2 display, HX711 quality; no guessed profile limits, role drift review.
- [ ] 2.3 Golden/negative versioned fixtures, parser/host/build test, evidence and status. Stop.

## 3. FWD-03 — Passive MQTT lifecycle/session (FWD-R06/07; TC-15…20)
- [ ] 3.1 Existing ready hook and effective committed metadata change; bounded nonblocking coalescing/retry, non-retained agreed delivery, recompute on reconnect, optional heartbeat off default, no per-report writes.
- [ ] 3.2 Distinct boot/session/generation/time quality, expiry/replay model, approved source binding/freshness contract, no implicit trust from payload/QoS/TLS. No active registration command, no global topic changes.
- [ ] 3.3 Disposable TLS MQTT, fake clock/reconnect/retain/negative tests and evidence; server auto proof only if actual contract verified. Stop.

## 4. FWD-04 — Security and safety regression (FWD-R08/09; TC-21…26)
- [ ] 4.1 Existing TLS/CA and exact route configuration, no credential fallback/secret leak, no config/relay/plan/OTA from registration, no ACL expansion. Security from first implementation; full negative suite here.
- [ ] 4.2 Real host supervisor-compatible reporting, STOP/HX711/OLED/relay/local plan invariants, timer wrap and storage/resource counters, actual PIO and isolated load fixtures; long automated through Firmware [autotest].
- [ ] 4.3 HIL TC-26 and mixed subcases separately BLOCKED absent explicit hardware authorization, previous HW/DEF unchanged. Stop.

## 5. FWD-05 — Compatibility, integration and qualification plan (FWD-R10/11; TC-27…32)
- [ ] 5.1 Legacy Tasmota/previous Enterprise 0.16 unchanged, native unknown safely ignored. Prior FWC telemetry publication, ACK/readback/persistence and MON-11 independent. Registered/replacement/reconnect fixtures.
- [ ] 5.2 Actual disposable Enterprise 0.17 where available; no duplicate, one controller, profile hints, trusted proof and manual review, no implicit authorization. If no server use L0/L3 fixture, L4 BLOCKED; server-only AC belongs to Enterprise.
- [ ] 5.3 Shared sanitized golden/negative fixtures with schema/manifest and QA evidence; long tests separated, TC-32 actual HIL BLOCKED until explicit admitted specific board/build. Keep all FWC/FWAT/AT/HW statuses and no production admission. Stop.

## 6. FWD-06 — Final handoff and owner review (full matrix)
- [ ] 6.1 Regression and exact version/build/profile links, 11 FWD-AC, 32 TC and 22 CMP, all trace/fixtures/tests actual levels and missing dependencies. Previous FWC/AT regression separate; no false PASS.
- [ ] 6.2 Firmware [autotest] and Enterprise 0.17 owners receive actual contract and fixtures/repro, report/test artifacts/patch/apply-check/rollback and manual guide, commands in message. No runtime edits outside approved scope.
- [ ] 6.3 Release version and archive only according actual approved Firmware roadmap and owner acceptance; no bump to 0.17, no next release, hardware gates unchanged. Stop.
