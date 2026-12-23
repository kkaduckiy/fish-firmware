# Tasks 0.4.0

## 1. Проанализировать RTC restore, boot GPIO2 и все пути POWER1
- [x] 1.1 Уточнить контракт и критерии приёмки
- [ ] 1.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 2. Реализовать fail-closed gate и запрет resume после reset
- [x] 2.1 Уточнить контракт и критерии приёмки
- [ ] 2.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 3. Реализовать немедленный debounced STOP и latched fault
- [x] 3.1 Уточнить контракт и критерии приёмки
- [ ] 3.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 4. Исключить обход через WebUI, MQTT, buttons и timers
- [x] 4.1 Уточнить контракт и критерии приёмки
- [ ] 4.2 Реализовать, добавить тесты, сохранить evidence и проверить regression
## 5. Проверить cold/warm/watchdog/brownout на LED и измерить GPIO; независимый hardware interlock
- [ ] 5.1 Уточнить контракт и критерии приёмки
- [ ] 5.2 Реализовать, добавить тесты, сохранить evidence и проверить regression

Stage 01: initial source audit and fail-closed contract recorded in stage01-audit.md. Task 1.2 remains open pending complete path audit and evidence.

Stage 02: permanent diagnostic POWER1 inhibit implemented at command and common power boundaries; host mask tests passed. Task 2.2 remains open pending target build and measured reset/output checks. STOP latch and complete bypass audit remain separate stages.

Stage 03a: diagnostic command STOP latch, boot-latched, explicit reset without resume, cancellation of virtual regression. Physical gate remains permanent. Hardware button assignment, debounce, independent STOP and target evidence pending; task 3.2 remains open.

Stage 03b: Stage 03a target logs confirm boot latch, explicit reset, virtual interruption and regression cancellation (467 ms elapsed, not stop latency), OpenSpec 13/13. Local GPIO13 active-low STOP polling and release debounce added; target verification and independent interlock pending. Task 3.2 remains open.

Stage 04a: configuration mutation guards for Module, Template, indexed/JSON GPIO and WebUI module/template saves. Stage 03b target regression cancellation and independent buttons confirmed; isolated short operation interruption pending. Task 4.2 remains open: restore/reset/OTA, direct GPIO and remaining paths require audit and target evidence.

Stage 04b: Stage 04a target evidence confirms console and WebUI guards and POWER2 OFF/ON. Runtime guards reject unsafe PowerOnState, PulseTime1, VRelay and SetOption0/73 mutations; common pulse timer inhibits channel 1. Target evidence pending; task 4.2 remains open.

Stage 04c: Stage 04b console checks passed. HX711 recovered with diagnostic logging; root cause deferred to FW-0.5.0. Reset, restore and firmware upload guards added; host regression passed. Target verification and remaining lifecycle paths pending; task 4.2 remains open.

Release acceptance: diagnostic development scope accepted on 2026-12-23; see fish/releases/0.4.0/report.md. Tasks 1.2–4.2 remain open for full path audit and physical qualification; 5.1/5.2 remain open. No archive or production approval.
