# 0.9.0 — Offline Plan

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Версионированный суточный план с целостностью и A/B
- Хранить полный план в LittleFS и три ближайшие точки RAM
- Проверить 100+ точек и предварительный предел 1024, измерить ресурсы
- UTC/time validity, no catch-up, expiry и dedup
- Проверить 24h offline, reboot и восстановление связи

## Capabilities
### New Capabilities
- `fish-fw-offline-plan`: Offline Plan

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
