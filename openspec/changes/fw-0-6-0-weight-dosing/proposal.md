# 0.6.0 — Weight Dosing

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Реализовать loss-in-weight по начальной и текущей массе
- Ввести timeout, no-flow, overshoot, invalid weight и safe stop
- Режим времени и режим массы через единый safety gate
- Тестировать симуляцию, LED и только после допуска стенд с мотором

## Capabilities
### New Capabilities
- `fish-fw-weight-dosing`: Weight Dosing

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
