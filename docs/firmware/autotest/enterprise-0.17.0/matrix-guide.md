# Матрицы автоматизированного тестирования Enterprise 0.17.0

**План, не результаты.** Строки FWD-TC заимствованы из исходного Product 0.17.0 с точными Given/When/Then, исходными requirement/AC и статусами. Не переприсваивать product-IDs, AT, FWC или ONB.

| Файл | Строк | Назначение |
|---|---:|---|
| test-matrix.csv | 32 | Master cases, исходные oracle и предлагаемые test steps |
| execution-matrix.csv | 77 | Отдельная проверка каждого применимого уровня, 70 NOT_RUN и 7 L5 BLOCKED |
| acceptance-matrix.csv | 11 | Обязательные evidence rows для каждого product AC |
| compatibility-evidence-matrix.csv | 22 | Сохранённые CMP class/disposition, план evidence |
| integration-matrix.csv | 9 | Сквозные L4 сценарии с ссылками ONB, не полная server acceptance |
| existing-at-links.csv | 22 | Исходные AT-001…022, кандидаты на повторное использование |
| traceability.csv | 8 | FWDA-R01…08, 16 process scenarios, links и scope |

CSV UTF-8 BOM, semicolon. Текущий Git и точный product контракт authoritative; reference files нельзя заменять. Старый FWAT 0.16 (65 execution rows, 22 FWC cases, 17 CMP) сохранён в исходном ZIP и CSV-копиях. Новые FWDA-* IDs относятся только к процессу, не firmware release. На FWDA-00 при коллизии с реальными registry согласовать новые ID с trace links и сохранить оригинал.

## Как исполнять

1. Выбрать целевой профиль/actual commit/version и доступные approved test dependencies. Привязать строку execution ID к одному или нескольким actual run IDs, каждый с конкретным профилем и build. Если missing actual source/contract/build/module/stack, обязательный уровень BLOCKED с причиной. Separate fixture results under scope.
2. Для case выполнить только соответствующую уровню часть original oracle из master. Например, L2 — compile and artifact sanity, не measured runtime; L3 — real broker transport, fixture publisher не native runtime; L4 — actual Enterprise server plus labeled publisher source, mock не L4. L0/fixture evidence для неизвестного wire — лишь предлагаемые данные, actual contract test blocked.
3. Stage assignment — earliest test planning, actual run only after FWD dependency approval. L4 in FWDA-05; L5 TC05/07/08/13/25/26/32 blocked, HIL not default. HIL-only TC26/32 master BLOCKED. TC26/32 dry-run validation is process test, not L5 evidence. Mixed cases can have software PASS but no physical admission.
4. Save status by level/build/profile, precise evidence: PASS/FAIL/BLOCKED/NOT_RUN/SKIP/N/A (reason required), timestamps, duration, seed, exact commit/bin SHA, fixture/schema hash, versions, log/metrics/JUnit/Allure. No hidden flakes; keep all attempts and previous actual result. N/A only with approved scope and justification. Physical unchanged even after software PASS.
5. AC passed only with applicable required evidence and owner review: if any mandatory required software assertion missing, mark gap/BLOCKED, don't aggregate fixture PASS into full. Physical verification is separate and stays BLOCKED. CMP not a permission claim; source classification unchanged. Referential rows are plan, not actual test coverage.
6. Integration matrix shares server test references, actual Enterprise owners verify complete ONB UI/RBAC/tenant audit etc. No close Enterprise criteria from simulated firmware or transport delivery. Identify source of each evidence row, actual publisher vs synthetic.
7. For resource tests record limits and measured values agreed beforehand, actual baseline ≥30min, burst ≥5min and ≥24h actual wall time software soak; tests stopped early have partial evidence only. Hardware soak not authorized. Keep run records outside original matrix; never overwrite source statuses.
