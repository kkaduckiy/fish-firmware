# Tasks 0.5.0

## 1. Адаптер измерений без блокировки tick
- [ ] 1.1 Уточнить контракт и критерии приёмки
- [ ] 1.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 2. Калибровка, tare, единицы граммы и индивидуальные коэффициенты
- [ ] 2.1 Уточнить контракт и критерии приёмки
- [ ] 2.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 3. Фильтрация, stale/disconnect/overload detection
- [ ] 3.1 Уточнить контракт и критерии приёмки
- [ ] 3.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 4. Проверить диапазон, повторяемость и ошибки калибровки
- [ ] 4.1 Уточнить контракт и критерии приёмки
- [ ] 4.2 Реализовать, добавить тесты, сохранить evidence и проверить regression

## Stage 01 — architecture audit
- [x] A.1 Inspect XSNS34 and record findings in stage01-audit.md
- [ ] A.2 Confirm implementation contract and hardware thresholds

## Stage 02a — startup recovery
- [x] B.1 Implement bounded nonblocking GPIO readiness polling and startup retry
- [x] B.2 Host test startup policy and millis wrap
- [ ] B.3 Target build and hardware startup regression
- [ ] B.4 Runtime disconnect recovery, freshness and calibration validity (next stages)
