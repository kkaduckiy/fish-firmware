# Fish FW-0.4.0 — Safety Controller

Дата: 2026-12-23. Статус: diagnostic development acceptance; финальная сборка с новым номером ожидает проверки. Не production.

## Этапы

| Этап | Что сделано | Зачем | Как проверено |
|---|---|---|---|
| 01 | Аудит путей POWER1 и RTC | Найти обходы | Анализ исходников; полный аудит открыт |
| 02 | Постоянная маска POWER1 | Не включать мотор в диагностике | 65536 масок, команды OFF; импульс GPIO2 при старте остаётся |
| 03a | STOP latch, отмена виртуального исполнения | Запрет автоматического возобновления | STOP, reset, regression cancellation |
| 03b | GPIO13 STOP, debounce | Локальная остановка | Host fixture, ручная функциональная проверка; latency не измерена |
| 04a | Module/Template/GPIO guards | Не менять защищённую распиновку | Консоль и WebUI |
| 04b | PowerOnState, PulseTime1, VRelay, SetOption0/73 guards | Закрыть штатные обходы | Команды отклонены, POWER2 работает |
| 04b-fix01 | Логирование HX711 | Диагностика отказа | Boot 46–49, вес 350 г; причина не установлена |
| 04c | Reset/Restore/OTA/Upload guards | Сохранить диагностическую конфигурацию | Boot 51/52, отрицательные команды, ручное подтверждение WebUI |

## Схема архитектуры

```mermaid
flowchart TD
  A[WebUI / MQTT / Buttons] --> B[Fish Supervisor XDRV97]
  S[Schedule: future] -.-> B
  B --> C[Safety Controller: fail-closed / STOP latch]
  C --> D[Virtual execution]
  C --> E[Physical POWER1 inhibited]
  E -.-> F[Independent hardware interlock: not implemented]
  F -.-> G[Motor disconnected]
  H[GPIO13 STOP] --> C
```

```mermaid
flowchart TD
  A[Reset / Restore / OTA / Upload] --> B[Lifecycle guard]
  B --> C[Denied in diagnostic profile]
  D[Backup / Restart / USB flash] --> E[Allowed]
```

## Evidence

Boot 51: Power On, HX711 init 390 ms, heap before init 21432 B. Boot 52: Software/System restart, init 390 ms. OtaUrl empty; write, Upgrade 1 and Reset 1 denied. HX711 348–349 g; calibration Ref 50, Cal 400, Max 20000, Tare -211. Heap 14304 B, Fish state 73 B, LittleFS free 1992 KiB. POWER1 OFF, POWER2 ON, StopLatched true, PhysicalActuation false, HardwareStopIntegrated false. WebUI checks manually confirmed, no separate evidence files. Host regression log alongside this report.

## Blockers

DEF-001 GPIO2 transient P0; HW-08 independent interlock and measured STOP latency; DEF-002 MQTT Exception 29 deferred to 0.8.0; DEF-003 HX711 init failure deferred to 0.5.0. All other entries in openspec/docs/blockers.md retained. Full path audit, UFS mutation, watchdog/brownout and hardware qualification remain open. No real motor.

## Final verification

Apply acceptance patch after Stage 04c. Run openspec validate --all --strict, build and USB flash. Verify FishVersion 0.4.0, FishSafetyStatus, Status 10, Sensor34 3, FishMemory, Power1, Power2. Version-only executable change; target build and OpenSpec CLI not run in preparation environment. Host tests executed on reconstructed Stage 04c sources (whitespace-tolerant application for upstream CRLF differences). Do not archive incomplete OpenSpec change.
