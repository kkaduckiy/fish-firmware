# 0.3.0 — Fish Supervisor

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Аудит существующего C++ ядра, wire и host tests; определить свободный XDRV ID
- Устранить drift шаблона и подготовить воспроизводимый профиль без секретов
- Перенести ядро без дублирования серверного контракта; собрать host tests
- Интегрировать lifecycle XDRV, неблокирующий tick и диагностический режим
- Реализовать FishVersion, FishStatus, FishInfo, FishDiagnostics, FishMemory
- Проверить reset, MQTT reconnect, heap и отсутствие физической активации

## Capabilities
### New Capabilities
- `fish-fw-supervisor`: Fish Supervisor

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
