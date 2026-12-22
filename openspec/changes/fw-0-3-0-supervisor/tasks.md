# Tasks 0.3.0

## 1. Аудит существующего C++ ядра, wire и host tests; определить свободный XDRV ID
- [x] 1.1 Уточнить контракт и критерии приёмки
- [x] 1.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 2. Устранить drift шаблона и подготовить воспроизводимый профиль без секретов
- [x] 2.1 Уточнить контракт и критерии приёмки
- [ ] 2.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 3. Перенести ядро без дублирования серверного контракта; собрать host tests
- [x] 3.1 Уточнить контракт и критерии приёмки
- [ ] 3.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 4. Интегрировать lifecycle XDRV, неблокирующий tick и диагностический режим
- [x] 4.1 Уточнить контракт и критерии приёмки
- [x] 4.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 5. Реализовать FishVersion, FishStatus, FishInfo, FishDiagnostics, FishMemory
- [x] 5.1 Уточнить контракт и критерии приёмки
- [x] 5.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 6. Проверить reset, MQTT reconnect, heap и отсутствие физической активации
- [x] 6.1 Уточнить контракт и критерии приёмки
- [ ] 6.2 Реализовать, добавить тесты, сохранить evidence и проверить regression

Stage 06 acceptance for 6.2: verify target build, blocked state after reset, sampled offline/online transitions after broker restart, stable heap against baseline, POWER1 remains OFF with motor disconnected. Task 3.2 remains open: execution core not integrated. Task 4.2 remains open until target lifecycle verification. Task 2.2 remains open until clean profile reproducibility verified. Task 5.2 refers to the five original diagnostic commands verified on target; expanded fields require regression under 4.2/6.2.

Stage 07 recovery criterion FAILED and deferred by user (FISH-FW-DEF-002); 6.2 remains open. Stage 08a virtual duration primitive host tests do not close 3.2. No hardware blockers removed.


Stage 08b: adapter wiring implemented; task 3.2 remains open pending execution policy and target verification.

Stage 08c: diagnostic execution policy and host fixture implemented; target build and test commands pending. Tasks 2.2, 3.2, 4.2 and 6.2 remain open. FISH-FW-DEF-002 deferred, not resolved.

Stage 08 target functional verification passed; Stage 09 host regression passed. Target runner, reset, timing, stability and strict CLI validation pending. Existing unchecked tasks remain open; full reference core not integrated and MQTT recovery defect deferred.

Stage 10: diagnostic development baseline accepted with limitations. Task 4.2 closed for the diagnostic lifecycle subset after target verification; 2.2, 3.2 and 6.2 remain open. Do not archive this change or represent it as production complete.
