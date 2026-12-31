# FW 0.5.0 — Stage 06c — Sensor Disconnect & Stale Detection

Статус 2026-12-31: Host PASS, OpenSpec strict PASS, ESP8266 Build PASS, основной сценарий Sensor34 113 и программно вызванный startup timeout на стенде PASS. Stale на устройстве остаётся NOT_VERIFIED. [Сборка](../../../docs/firmware/stage06c/BUILD.md) · [Результаты и журнал](../../../docs/firmware/stage06c/SENSOR34_113_RESULT.md).

## Архитектура

```mermaid
flowchart TD
  A[XSNS34 startup/runtime] --> B[FishHxHealth]
  C[Snapshot age and validation] --> D[Classifier]
  B --> D
  E[Calibration and local stability copy] --> D
  D --> F[Sensor34 113]
```

FishHxHealth хранит счетчик startup timeout и два активных признака (до 8 байт). RuntimeTimeout снимается после нового окна, StartupTimeout — после успешной инициализации. Исторические счетчики не блокируют восстановление. Команда 113 читает состояние без изменения глобального окна стабильности. Stale определяется существующим snapshot age; после явной инвалидации причина Unavailable. Физическое отключение не отличимо от других причин отсутствия готовности ADC. ADC rail пока не подключен (06d). Политика квалификации восстановления — 06e. Ошибка выделения памяти при инициализации не считается startup timeout.

## Проверка (до 8 минут)

1. Собрать и прошить целевой ESP8266. При стабильном грузе: Backlog Sensor34 113; Sensor34 102; Sensor34 90; FishSafetyStatus; Power1; Power2. Ожидается State 1, Flags 0, Valid 1, Stable 1.
2. Sensor34 91; затем Sensor34 113. Ожидается Injected (1024) и Valid 0. Через 3 секунды повторить 113: RuntimeTimeout (8) при срабатывании тайм-аута.
3. Sensor34 92; подождать 15 секунд; Backlog Sensor34 113; Sensor34 102; Sensor34 90; FishMemory; FishSafetyStatus; Power1; Power2. Ожидается восстановление Ready, Flags 0, счетчик runtime увеличен, POWER1 OFF, POWER2 ON.
4. Если Ready не достигнут, сохранить журнал, не повторять длительные испытания.

AT-001/002/003/016 получают частичное стендовое evidence 06c. Проверки Stale, расширенная регрессия и аппаратная квалификация остаются открыты. HW-07 / FISH-FW-DEF-001 остаётся OPEN P0.
