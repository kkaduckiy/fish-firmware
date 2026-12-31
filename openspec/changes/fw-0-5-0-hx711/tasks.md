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
- [x] B.3 Target build and hardware startup regression (Boot 55 and 56; include path fix)
- [ ] B.4 Runtime disconnect recovery, freshness and calibration validity (next stages)

## Stage 02b — runtime recovery
- [x] C.1 Implement nonblocking GPIO reads and timeout recovery
- [x] C.2 Host policy tests for timeout, retry and wrap
- [ ] C.3 Target build and normal hardware regression
- [ ] C.4 Controlled fault injection, recovery and repeated-cycle heap checks
- [ ] C.5 Full freshness and calibration validity contract (later stages)

## Stage 06a - fault architecture audit
- [x] F.1 Audit existing fault paths and record FD-01..12
- [ ] F.2 Implement typed fault contract and qualify thresholds (06b-06f)

## Stage 06b - fault classification
- [x] F.3 Implement standalone typed classifier and host combination tests
- [ ] F.4 Integrate runtime evidence and qualify recovery (06c-06f)

## Stage 06c — Sensor Disconnect & Stale Detection
- [x] F.5 Integrate Sensor34 113 and verify the main bench scenario plus software-induced startup timeout against the identified ESP8266 image. [PASS and primary evidence](../../../docs/firmware/stage06c/SENSOR34_113_RESULT.md).
- [ ] F.6 Verify Stale on target with a controlled partial-sample fixture (NOT_VERIFIED).

## Stage 06d — Saturation & Range
- [x] F.7 Observe both signed ADC rails before filtering and combine with configured range in Sensor34 113; preserve legacy reason codes.
- [x] F.8 Run host boundary/window regressions and build the ESP8266 profile. [PASS and build SHA-256](stage06d-saturation-range.md).
- [ ] F.9 Verify rail and range behavior on a qualified target fixture.
