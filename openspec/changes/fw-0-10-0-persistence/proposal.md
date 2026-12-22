# 0.10.0 — Persistence

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Атомарная запись конфигурации, плана и журнала
- CRC/version, recovery после power loss и износа flash
- Durable execution IDs и запрет повторной дозы
- Backup/restore и OTA recovery без потери safety state

## Capabilities
### New Capabilities
- `fish-fw-persistence`: Persistence

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
