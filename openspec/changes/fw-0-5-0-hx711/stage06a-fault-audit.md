# FW 0.5.0 — Stage 06a: Fault Detection Architecture Audit

Дата: 2026-12-25. База: архив Stage05c + патчи 05d, 05e, 05f, применённые к извлечённым исходникам. Статический аудит; рабочий код не изменён. Production NO-GO.

## Фактическая архитектура

```mermaid
flowchart TD
 DAT[HX711 DAT] --> READ[HxTryRead]
 READ --> R[FishHxRuntime]
 READ --> F[TrimmedMean10]
 F --> RAW[RawSnapshot / Calibration]
 F --> W[Weight calculation]
 W --> S[WeightSnapshot]
 S --> V[Validation / Stability]
 R --> N[Future Fault Classifier]
 RAW --> N
 V --> N
 N --> G[Future Supervisor gate]
```

XSNS34 остаётся единственным владельцем GPIO. Новый классификатор должен получать типизированные данные, не читать JSON и не управлять реле.

## Findings

| ID | Наблюдение в исходниках | Решение |
|---|---|---|
| FD-01 | FishHxFault — инъекция, а не классификатор реальных отказов | Сохранить отдельную ответственность |
| FD-02 | HxRuntime.expired: 2000 мс без успешного чтения; освобождение Hx, retry 5 с | Различать отсутствие данных, timeout и восстановление; не утверждать физический disconnect по одному timeout |
| FD-03 | FishHxSnapshot.get: age >=2000 мс; invalidate возвращает UINT32_MAX | Разделить stale и invalidated; не менять существующие коды 0–5 |
| FD-04 | HxTryRead декодирует весь signed 24-bit диапазон; фильтр отбрасывает крайние отсчёты | Проверять насыщение до фильтра; отдельно положительный и отрицательный rail |
| FD-05 | FishHxValidation.range: signed < -2 г или > MaxWeight | Не считать MaxWeight паспортным пределом датчика; пороги предварительные |
| FD-06 | FishGetWeightSnapshot требует factor, fixed tare и отсутствие absconv | Отдельный статус конфигурации и калибровки; raw stream независим |
| FD-07 | HxWeight возвращает 0 при отсутствии свежего окна | Не использовать legacy API для разрешения дозирования |
| FD-08 | Xsns34 обновляет стабильность до последующего чтения; 102 использует локальную копию | Единый владелец обновления; запросы без изменения состояния; проверить порядок tick |
| FD-09 | Нестабильность не равна отказу; valid и stable независимы | Для запуска требовать стабильность; во время дозирования отдельная политика |
| FD-10 | HxCalibrationSafe проверяет только POWER1; активный новый сеанс не входит в eligible веса | Будущий gate обязан учитывать калибровку и независимый STOP |
| FD-11 | Startup timeout логируется отдельно; HxTimeoutCount увеличивается при runtime timeout | Раздельные причины и счётчики; отсутствие Hx не доказывает обрыв |
| FD-12 | RawSnapshot проверяет диапазон после фильтра, не насыщение отдельных отсчётов | Rail detection до фильтра; HIL с безопасной оснасткой |

## Предлагаемый контракт (не реализован)

Отдельные флаги причин, состояние INITIALIZING/READY/FAULT/RECOVERING/CALIBRATING, sequence, age, counters, valid, stable. Приоритет отображения не должен скрывать одновременные причины. Коды существующего Sensor34 102 сохраняются. Номера новых команд согласовать после аудита коллизий. Диагностический fault injection не считать физическим отказом. Не вводить автоматический запуск после восстановления.

```mermaid
stateDiagram-v2
 [*] --> Initializing
 Initializing --> Recovering: first valid sample
 Recovering --> Ready: qualified fresh windows
 Ready --> Fault: invalid or timeout
 Fault --> Recovering: sensor returns
 Recovering --> Fault: invalid
 Ready --> Calibrating: calibration start
 Calibrating --> Recovering: session ends
 Calibrating --> Fault: sensor loss
```

```mermaid
sequenceDiagram
 participant D as DAT
 participant X as XSNS34
 participant F as Fault policy
 participant S as Supervisor (future)
 D-->>X: no ready sample
 X->>F: stale or runtime timeout
 F-->>S: inhibit / stop request
 Note over X: runtime timeout >= 2000 ms; retry after 5000 ms
 D-->>X: ready again
 X->>F: new windows
 F-->>S: recovered, no automatic restart
```

Тайминги текущего кода: tick номинально 100 мс, окно 10 отсчётов (~1 с), stale 2 с, runtime timeout 2 с, startup wait 1 с, retry 5 с. Это пороги, не гарантированные end-to-end сроки. Порог насыщения, число окон восстановления и допустимое время остановки требуют квалификации.

## Следующие этапы
06b — типизированные причины и чистый классификатор; 06c — интеграция timeout/stale; 06d — saturation/range; 06e — recovery; 06f — regression. AT-001/002/003/016 расширить сценариями, не создавать дубликаты. AT-008 и AT-005 остаются открытыми. Все аппаратные блокеры сохраняются. Ручные тесты 0 минут; сборка и прошивка не нужны. OpenSpec strict на стороне пользователя; не закрывать общие задачи до evidence.

Fix01: documentation patch rebased on operator source archive; existing autotest history preserved. No new runtime audit or tests.
