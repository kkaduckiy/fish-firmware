# 0.5.0 — HX711 Integration

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Адаптер измерений без блокировки tick
- Калибровка, tare, единицы граммы и индивидуальные коэффициенты
- Фильтрация, stale/disconnect/overload detection
- Проверить диапазон, повторяемость и ошибки калибровки

## Capabilities
### New Capabilities
- `fish-fw-hx711`: HX711 Integration

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
