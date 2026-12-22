# Design 0.3.0

## Context
См. openspec/docs/baseline-0.2.0.md и blockers.md.

## Decisions
1. Аудит существующего C++ ядра, wire и host tests; определить свободный XDRV ID. Реализация должна иметь проверяемый результат, не обходить safety gate и не раскрывать секреты.
2. Устранить drift шаблона и подготовить воспроизводимый профиль без секретов. Реализация должна иметь проверяемый результат, не обходить safety gate и не раскрывать секреты.
3. Перенести ядро без дублирования серверного контракта; собрать host tests. Реализация должна иметь проверяемый результат, не обходить safety gate и не раскрывать секреты.
4. Интегрировать lifecycle XDRV, неблокирующий tick и диагностический режим. Реализация должна иметь проверяемый результат, не обходить safety gate и не раскрывать секреты.
5. Реализовать FishVersion, FishStatus, FishInfo, FishDiagnostics, FishMemory. Реализация должна иметь проверяемый результат, не обходить safety gate и не раскрывать секреты.
6. Проверить reset, MQTT reconnect, heap и отсутствие физической активации. Реализация должна иметь проверяемый результат, не обходить safety gate и не раскрывать секреты.

## Risks / Trade-offs
ESP8266 Heap 15–16 KiB при TLS; избегать блокирующих операций и динамических буферов. Не считать планируемые пределы доказанными.

## Migration / Rollback
Сохранить локальный baseline firmware/config, проверить совместимость форматов, при отказе вернуть предыдущую сборку; мотор отключен.

## Open Questions
Аппаратные и контрактные вопросы из blockers.md; конкретные пороги согласовать до реализации.

## Embedded lifecycle increment
Keep host reference unchanged. A fixed-size diagnostic lifecycle subset observes millis() and MQTT connection once per second; it does not implement wire, operations or storage. Boot is BLOCKED, clock discontinuity of at least half the uint32 range is sticky CLOCK_FAULT until reboot. Normal wrap is supported; elapsed counter saturates. Network transitions are sampled, not a durable event journal. LogicalOn=false and Latched=true describe only Fish state, not actual GPIO. CoreIntegrated=false until execution integration is proven. No new commands or actuator interfaces. Target state budget 24 B for lifecycle object, excluding existing diagnostics and code.

## Stage 08a — virtual duration primitive
Single-use fixed-size virtual state machine, explicit hard limit, wrap-safe tick, stop and sticky terminal states. No production authorization or physical output. Host-only exercise until adapter and policy integration are designed. No new MQTT or console commands. Recovery crash deferred to FW-0.8.0, production gate remains.


Stage 08b: XDRV owns and ticks a virtual execution object; read-only HAL projects virtual output. No start ingress; target remains IDLE. No physical output or authorization claim.

## Stage 08c — diagnostic execution policy
Fixed three-second virtual fixture, five-second hard limit, no caller-supplied duration. Explicit test commands are diagnostic only and never grant physical permission. Reject concurrent start and sticky execution fault; stop on lifecycle fault. Terminal completed/interrupted fixtures may be replaced. No production authorization, wire ingress, deduplication or persistence. Existing telemetry-only ACL remains required; diagnostic commands use normal Tasmota command dispatch, not a separate authenticated ingress. One-second tick means completion observation can be delayed. No physical timing guarantee.

## Stage 09 diagnostic regression
Nonblocking 100-cycle runner shares the virtual policy, rejects manual start while active, permits cancellation via either stop command. Three-second virtual fixture, at least one-second inter-cycle interval, observed completion window 3000–5000 ms. One-second tick sampling is not a physical deadline guarantee. Heap minimum sampled at ticks; no persistence or automatic resume after reset. Runner state 24 bytes on host. No GPIO access or new MQTT authorization.

## Stage 10 audit
Virtual hard limit validates input only; tick is cooperative and cannot enforce an independent cutoff. Standard DecodeCommand is not a local-only authorization boundary. Retain telemetry-only ACL. Safety release must audit all native POWER paths, boot restore and independent interlock before any physical actuator connection. Proposed 50 ms tick is a design target, not a proven latency bound.
