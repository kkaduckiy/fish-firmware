# Tasks — FWDA-00…06

В каждом этапе — сверка актуального AGENTS, real Git, approved FWD dependencies; сохранение status/evidence/HW. Не начинать следующий без подтверждения. Код тестов не изменяет runtime; при дефекте передать производственной команде. Никакого HIL из данного задания.

**FWDA-01 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** G0 принят с ограничениями, G1 утверждён по варианту A. Выполнены L0, проверки безопасности runner. Доказательства реального сериализатора и сборки L1/L2 BLOCKED. Пределы приёмки сохранены.

**FWDA-02 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Пройдены проверки сбоев модели. Реальный модуль, L1/L2 и физические сценарии BLOCKED.

**FWDA-03 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Пройдены хост-проверки и синтетический прогон на TLS Mosquitto. Реальный Native и L4 остаются BLOCKED.

**FWDA-04 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Пройдены 27 программ C++ с UBSan и короткая проверка модели. Фактическая целевая сборка, полный soak и HIL остаются открытыми.

**FWDA-05 · ПРИНЯТ С ОГРАНИЧЕНИЯМИ.** Legacy с синтетическим источником и фактическим Enterprise. Native, полный E16 стек, нагрузка и HIL открыты.

**FWDA-06 · REVIEW.** Итоговая матрица и программная регрессия, аппаратные L5 и незапущенные уровни сохранены.

## 0. FWDA-00 — Аудит и привязка тестового процесса
- [x] Зафиксировать actual FW/Enterprise HEAD, активный FWD/FWC/FWAT, test registry, storage/schema/topic/profile, доступность реальных модулей и точных toolchains.
- [x] Проверить manifest, previous sources, 32 FWD, 22 CMP, 11 AC, AT-001…022 и newer; current Git authoritative. Сверить все блокеры, не заменять snapshots.
- [x] Внести additive FWDA change в фактический OpenSpec; FWD delta не изменять/не дублировать. Strict validation; test strategy and risk gaps.
- [x] Согласовать scope, exact fixtures/proof, evidence levels, prerequisites и маршрут дефектов. No runtime edits; FWD-TC-01/02.
- [x] Патч, отчёт, описание с диаграммами, тестовые результаты, manual ≤15 min, команды; остановиться.

## 1. FWDA-01 — Runner, schema, profiles, fixtures
- [x] Реализовать preflight/dry-run safety boundary, positive control, source provenance and HIL default-deny; test runner failure gates from first stage.
- [ ] Shared golden/negative fixture manifest and real serializer/schema compatibility; malformed/fuzz, privacy canaries, size, unknown types.
- [ ] TTGO POWER1/POWER2 and HX711 quality, Sonoff confirmed logical count/unknown profiles; L0/L1/L2 TC09…13, L4 later / L5 blocked.
- [ ] Build only actual approved env, no flash. Test evidence separate; apply actual available dependencies only.
- [ ] Stage artifacts, manual ≤15min, owner review.

## 2. FWDA-02 — Identity, durable store and fault injection
- [ ] Actual identity module, initialized once, deterministic repeat/boot/reconnect/name/IP, approved store version and migration policy.
- [ ] Fault injection at persistence boundaries/CRC/old/new schema/record; no-op writes, no unsafe restore, calibration/plan/safety unchanged; TC03…08 L1/L2, L3/L4 later or as applicable.
- [ ] TC05/07/08 physical subcases gated BLOCKED; no actual factory reset or reflash.
- [ ] Stage artifacts and owner review.

## 3. FWDA-03 — MQTT lifecycle, trust and negative security
- [ ] Disposable exact TLS broker and source ACL, capture route/subscriptions/publish; preflight refuses unrelated endpoint. Positive control and invalid CA/host/credential/route.
- [ ] Ready/effective change/coalesce/no-op, reconnect storm, old frame, time quality, retained and replay, shared/foreign/revoked/clone; distinct source proof and delivery.
- [ ] TC14…23 L0–L3 and relevant TC03/05 broker rows, independence of 0.16 periodic T and discovery; no prohibited cmd/config/relay/plan/OTA/credential mutation. L4 later.
- [ ] Protect state/queue and actual data; failure records no blind retry.
- [ ] Stage artifacts and owner review.

## 4. FWDA-04 — Safety, build, load and soak
- [ ] Real host regression fake clock wrap, supervisor, STOP/plan/HX711/OLED and no side effects; UBSan existing runner, positive control.
- [ ] Actual target build and provenance; approved rate/budget versus baseline, bounded queue/min heap where available, store writes and latency counters. TC24/25.
- [ ] Automate ≥30min baseline, ≥5min agreed discovery burst, ≥24h software soak plus repeated reconnect; record wall time, interruptions and measured metrics. No partial/speedup as full 24h.
- [ ] All mixed physical rows and TC26 L5 remain BLOCKED; dry-run proves gate only. No HIL or flash. P0 stops.
- [ ] Stage artifacts and owner review.

## 5. FWDA-05 — Actual Enterprise integration and backward compatibility
- [ ] Establish disposable verified Enterprise 0.17 with actual broker/DB; actual E16 baseline if available; missing dependency BLOCKED, fixtures separately.
- [ ] TC27…30 and all applicable L4 rows; FWDA-INT-01…09; shared contract and exact approved fixture/native runtime provenance.
- [ ] Manual/confirm/trusted auto policy with actual source/freshness, candidate/controller idempotency, registered reconnect, clone/reset/rename/archive, profile changes, scope/ACL, observe-only permissions. Server-only UI/RBAC/full ONB acceptance stays with Enterprise.
- [ ] Regression FWC-TC-01…22, FWAT matrices and actual AT links; no fabricated history, T/S/retention independent, typed ACK/PERSISTED unchanged; reuse previous tests, record new run IDs only.
- [ ] Actual server load and failure tests separately; metrics and controls; no real target connection or hardware promotion. Stage artifacts and owner review.

## 6. FWDA-06 — Final regression, evidence and handoff
- [ ] Execute applicable approved suites for exact commits/profiles; record missing required levels as BLOCKED, no claim full PASS from partial runs, previous evidence retained.
- [ ] TC31 report integrity/dry-run, TC32 L5 BLOCKED, all 7 L5 rows unchanged; compare HW/DEF/Q/AT gates before/after.
- [ ] Complete per-level execution, AC, CMP, integration, AT linkage and shared evidence manifest; JUnit/Allure and measured artifacts; report gaps/defects to owners.
- [ ] Patch, report, separate detailed stage MD with diagrams, separate test results, manual ≤15min and actual commands; final review. No version bump, archive or subsequent stage/release without explicit owner approval.
