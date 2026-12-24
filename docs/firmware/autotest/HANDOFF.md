# Handoff — 2026-12-24 / v0.5.0-docs.2
От Firmware к Firmware [autotest]. Принять AT-001–022 из BACKLOG.md. Начать с AT-001/002/003/010. Сначала сверить исходники и версию прошивки, затем реализовать runner. Не считать наличие карточки реализацией.

Вход: актуальный Git commit, build hash, BACKLOG, TEST_MATRIX, CURRENT_STATE, BLOCKERS. Выход: patch, результаты, ссылки на evidence, обновлённая матрица. При конфликте версий остановиться и согласовать merge; не перезаписывать чужие статусы.

```mermaid
flowchart LR
 F[Firmware] --> B[Backlog in Git] --> A[Autotest] --> E[Evidence] --> F
```

Stage05a: extend AT-008/016 with CAL-01–08 audit scenarios; do not duplicate IDs. No new test execution.

Stage05b: AT-016 host arithmetic evidence PASS; HIL and integration remain open. AT-008 unchanged.

Stage05c: standalone session host UBSan PASS; AT-008/016 partial evidence only. Driver integration, persistence and HIL pending. Next 05d. All blockers retained.

Stage05d: diagnostic capture implementation; 16 HX host suites PASS, target build and HIL pending. AT-008/016 remain open; no commit, all blockers retained. docs.6.

Stage05e / docs.7: 05d hardware smoke accepted (candidate 400/-211, cancel retained Ref50; OpenSpec 13/13). Commit 112 implemented; native save request only, durability pending restart HIL. CAL-09 exact read-only 3 allowed. 16 HX host suites PASS. AT-008/016 remain open; power-loss and repeated writes deferred; all hardware blockers retained.
