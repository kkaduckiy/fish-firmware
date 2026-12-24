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
