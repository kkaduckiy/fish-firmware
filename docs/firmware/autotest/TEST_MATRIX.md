# Матрица покрытия

| Источник | ID | Автоматизация | Evidence текущего build |
|---|---|---|---|
| 0.5.0/04d | AT-001 | Не подтверждена | PENDING |
| 0.5.0/04d-fix01 | AT-002 | Не подтверждена | PENDING |
| 0.5.0/02c–04d | AT-003 | Не подтверждена | PENDING |
| 0.5.0/03d | AT-004 | Не подтверждена | PENDING |
| 0.5.0; HW-09 | AT-005 | Не подтверждена | PENDING |
| 0.3.0/09; 0.4.0 | AT-006 | Не подтверждена | PENDING |
| 0.3.0/07; 0.8.0 | AT-007 | Не подтверждена | PENDING |
| 0.5.0 | AT-008 | Не подтверждена | PENDING |
| 0.4.0; HW-07 | AT-009 | Не подтверждена | PENDING |
| autotest | AT-010 | Не подтверждена | PENDING |
| HW-08 | AT-011 | Не подтверждена | PENDING |
| HW-09; 0.8.0 | AT-012 | Не подтверждена | PENDING |
| HW-10 | AT-013 | Не подтверждена | PENDING |
| DEF-003 | AT-014 | Не подтверждена | PENDING |
| 0.5.0/03d D; 08 | AT-015 | Не подтверждена | PENDING |
| HW-04/06; 0.5.0/05 | AT-016 | Не подтверждена | PENDING |
| CFG-01; NET-01 | AT-017 | Не подтверждена | PENDING |
| FISH-DEF-MQTT-001 | AT-018 | Не подтверждена | PENDING |
| 0.3.0/09 | AT-019 | Не подтверждена | PENDING |
| 0.4.0/04 | AT-020 | Не подтверждена | PENDING |
| HW-05 | AT-021 | Не подтверждена | PENDING |
| 0.3.0 AUD-030 | AT-022 | Не подтверждена | PENDING |

Stage05a CAL-01–08 map to AT-008 (transaction/persistence) and AT-016 (validation/capture). Evidence PENDING.

Stage05b: AT-016 standalone host arithmetic PASS; command and HIL scenarios pending.

Stage05c: standalone session host UBSan PASS; AT-008/016 partial evidence only. Driver integration, persistence and HIL pending. Next 05d. All blockers retained.

Stage05d: diagnostic capture implementation; 16 HX host suites PASS, target build and HIL pending. AT-008/016 remain open; no commit, all blockers retained. docs.6.

Stage05e / docs.7: 05d hardware smoke accepted (candidate 400/-211, cancel retained Ref50; OpenSpec 13/13). Commit 112 implemented; native save request only, durability pending restart HIL. CAL-09 exact read-only 3 allowed. 16 HX host suites PASS. AT-008/016 remain open; power-loss and repeated writes deferred; all hardware blockers retained.

Stage05f / docs.8: Stage05e target boot and OpenSpec 13/13 confirmed by operator. Commit Ref50 -> 350, Cal400/Tare-211 unchanged; Boot82 -> 85 (intermediate boots not documented), Ref350 retained. CAL-09 read allowed and two writes rejected twice. Zero valid/stable; reloaded 350g valid but Stable0 Span28, eventual stability not observed. Heap 14344 before/after commit, final 14408. Host regression 17 suites PASS including 1024 session scenarios. No driver/flash simulation claimed. AT-008/016 remain open: changed factor/tare retention, power interruption, malformed command dispatch, physical loss, eventual stability; AT-005 repeated heap checks. All hardware blockers retained. Next Stage06 fault detection; no extra manual test for test-only patch.


## Autotest synchronization / docs.9
AT-001/002/003/010 IMPLEMENTING. Source archive contains baseline HIL with .env; previous extended runner absent. Historical 04d-fix01 100/100 reported in prior review; not current build acceptance. New host run: 13 Python tests PASS; C++ boundary test UBSan PASS (251 delays, wrap, repeated reads, manual expiry). HIL current build NOT_RUN. Stress polling 250 ms pause, local lock, JUnit/Allure JSON and optional local build SHA-256 implemented. Exact phase/boundary coverage, serial raw logs, commit identity, cancellation verification and Allure rendering pending. All hardware blockers unchanged.


## Autotest Stage 03 / docs.10
Smoke empty platform (valid stable 0–2 g); regression retains 348–352 g. Host 25/25 PASS; empty-platform HIL NOT_RUN. Stage02 operator 13/13 PASS, Smoke PASS, long regression RUNNING; archive pending. AT-001/002/003/010 remain open. No hardware blockers changed. Apply after active regression completes. See STAGE03.md.

## Autotest Stage 04 / docs.11
Operator Stage03: 25/25 host PASS, empty smoke PASS, stress regression 100/100 PASS (archive artifacts(1).tar, run 20261224T184213258663Z). AT-001/002 execution PASS; implementation acceptance remains open pending full evidence review. AT-003 host evidence and AT-010 partial evidence retained. AT-004 IMPLEMENTING: native Sensor34 101/98, cancellation 99, 30 minutes, zero unavailable, age <2000 ms, native min/max/mean/variance recorded; CSV and JSON evidence. Host 31/31 PASS; HIL NOT_RUN. All blockers unchanged.

## Autotest Stage 05 / docs.12
AT-004 RUNNING per operator; evidence pending. AT-005 IMPLEMENTING: read-only 24h soak, 30s pause between polls, CSV/JSON/JUnit/Allure, uptime and safety checks. Host 38/38 PASS (virtual clock); HIL NOT_RUN. Trend metric first versus last decile median heap; threshold requires operator agreement before launch. No blockers closed.

## Autotest Stage 06 / docs.13
AT-004 HIL PASS: artifacts(2).tar, 1658 samples, 0 unavailable, max age 1621 ms, min heap 12352 B. AT-005 Windows host 38/38 and smoke PASS; preflight rejected 351 g, 24h deferred; Task CLI forwarding unresolved. AT-008/016 IMPLEMENTING: read-only calibration checkpoints, host 44/44 PASS; restart/fault and physical range HIL pending. No hardware blockers closed.

## Autotest Stage 06b / docs.14
Stage06 Windows 44/44, smoke and 0/350 g checkpoints PASS (artifacts(3).tar). Seven calibration fields and build hash match. AT-008/016 IMPLEMENTING: offline comparator CAL-P01 host 53/53 PASS; existing load comparison PASS; restart/power/fault HIL NOT_RUN. AT-005 deferred; all hardware blockers unchanged. See STAGE06B.md.


## Stage 06c — docs.15
CAL-P02 restart comparison PASS (operator JSON: uptime 14009 -> 33, all seven fields unchanged, SHA-256 8c56a29854c9a3ab58381a2f4bf83a33cc31fe54a7686a6db22e6b870d213d10). Raw events not audited. CAL-P04/P05 implementation: single native 20s diagnostic injection, host tests 59 PASS, HIL NOT_RUN. AT-008/016 remain partial; AT-005 deferred; all hardware blockers unchanged.

## Stage 06d — docs.16
Stage06c Windows host 59/59, smoke and fault-recovery PASS (operator log and artifacts(4).tar). CAL-P04/P05 software injection PASS. CAL-P03 implementation: operator-attested power cycle, offline probe, recovery, calibration comparison; host 66/66 PASS, HIL NOT_RUN. AT-008/016 partial; AT-005 deferred; all hardware blockers unchanged. See STAGE06D.md.

## Stage 07a
CAL-P03 Power Cycle PASS по консольному выводу оператора; архив не проверен. Smoke default 350 g; explicit 0 supported. AT-020 locked virtual start rejection implemented; HIL NOT_RUN; AT-006/019 remain open. Host 86/86 PASS. AT-005 deferred; all hardware blockers retained.


## Stage 07b (docs.18)
AT-019/020: native host regression 100 virtual operations, cancellation and concurrent start: PASS; pytest 87 passed. HIL NOT_RUN; Stage 07a HIL evidence pending. AT-005 deferred; hardware blockers unchanged.

### Stage 07b.1
Stage 07a Windows 86 PASS, smoke and guards HIL PASS (console); Stage 07b WSL 87 PASS. AT-019/020 virtual HIL implementation host 93 PASS; device NOT_RUN. AT-005 deferred; all blockers unchanged. See STAGE07B1.md.

## Stage 07c
AT-006 restart-during-running: implemented, host tests PASS (101), HIL NOT_RUN. See STAGE07C.md. Stage 07b.1 PASS; two prior FAIL attempts retained as operator-reported procedural errors. AT-005 deferred; hardware blockers unchanged.

### Stage 08a
Stage 07c HIL PASS; AT-006 implemented scenario accepted. AT-007 network baseline implemented, host 108 PASS, HIL NOT_RUN. AT-012/017 NOT_VERIFIED. AT-005 deferred; all blockers retained. See STAGE08A.md.


Stage06a (Firmware audit, rebased on supplied source): FD-01..12; AT-001/002/003/016 add stale vs timeout, startup failure, ADC rails before filtering, read-only diagnostics and recovery without automatic restart. Existing autotest evidence and statuses retained; no new execution or closure. Next Firmware 06b.
