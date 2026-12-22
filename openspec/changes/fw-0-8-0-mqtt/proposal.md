# 0.8.0 — MQTT Integration

## Why
Следующий инкремент независимой прошивки Fish.

## What Changes
- Сверить fish/1 wire с Fish Enterprise и версионировать контракт
- Device identity, hello/heartbeat, plan/event/ack и идемпотентность
- Ограничить размер сообщений 1200 bytes включая overhead; согласовать chunking
- Проверить ACL deny, чужой CA, reconnect и firewall persistence
- Не разрешать физические команды без safety gate и серверного допуска

## Capabilities
### New Capabilities
- `fish-fw-mqtt`: MQTT Integration

## Impact
Tasmota custom environment, Fish firmware, тесты и документация. Safety blockers сохраняются.
