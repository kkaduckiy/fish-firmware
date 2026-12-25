# Autotest
Начать с [HANDOFF](HANDOFF.md), [BACKLOG](BACKLOG.md), [TEST_STRATEGY](TEST_STRATEGY.md). Runner: fish/hil/runner.py. [Матрица](TEST_MATRIX.md), [результаты](TEST_RESULTS.md).


## Autotest synchronization / docs.9
AT-001/002/003/010 IMPLEMENTING. Source archive contains baseline HIL with .env; previous extended runner absent. Historical 04d-fix01 100/100 reported in prior review; not current build acceptance. New host run: 13 Python tests PASS; C++ boundary test UBSan PASS (251 delays, wrap, repeated reads, manual expiry). HIL current build NOT_RUN. Stress polling 250 ms pause, local lock, JUnit/Allure JSON and optional local build SHA-256 implemented. Exact phase/boundary coverage, serial raw logs, commit identity, cancellation verification and Allure rendering pending. All hardware blockers unchanged.

## Stage 07c
AT-006 restart-during-running: implemented, host tests PASS (101), HIL NOT_RUN. See STAGE07C.md. Stage 07b.1 PASS; two prior FAIL attempts retained as operator-reported procedural errors. AT-005 deferred; hardware blockers unchanged.

### Stage 08a
Stage 07c HIL PASS; AT-006 implemented scenario accepted. AT-007 network baseline implemented, host 108 PASS, HIL NOT_RUN. AT-012/017 NOT_VERIFIED. AT-005 deferred; all blockers retained. See STAGE08A.md.
