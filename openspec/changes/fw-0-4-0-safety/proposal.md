# 0.4.0 — Safety Controller

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Проанализировать RTC restore, boot GPIO2 и все пути POWER1
- Реализовать fail-closed gate и запрет resume после reset
- Реализовать немедленный debounced STOP и latched fault
- Исключить обход через WebUI, MQTT, buttons и timers
- Проверить cold/warm/watchdog/brownout на LED и измерить GPIO; независимый hardware interlock

## Capabilities
### New Capabilities
- `fish-fw-safety`: Safety Controller

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
