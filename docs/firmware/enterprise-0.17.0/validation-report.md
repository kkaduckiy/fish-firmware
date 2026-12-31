# Проверка пакета FWD-CODEX-0170 v1.0.0

Дата: 26.12.2026. **Пакет документации подготовлен; реализация NOT_STARTED.**

## Проверенные исходные материалы

| Архив в reference/packages | SHA-256 исходных байтов |
|---|---|
| fish-0.17.0-openspec-package-v1.0.0.zip | f1830aeb1b7cb7881a2b3dd7b421d06191a3b7dfd6dd806259049fe8c344e0b1 |
| fish-firmware-enterprise-0.16.0-openspec-package-v1.0.0.zip | d1dac7095a1cc4aa69775f2248cdeb518ecf7e30d06cb67df251c443bcb85e13 |
| fish-firmware-enterprise-0.16.0-autotest-openspec-package-v1.0.0.zip | 6451354506e7275c189818f46a897b458d2efd7a44df5785f4c097a9e26a63de |

Каждый архив сохранён без изменения байтов. В процессе подготовки проверены CRC и вложенные SHA256SUMS. Скопированные отдельно 14 исходных reference-файлов имеют те же байты, что соответствующие записи исходных архивов; список в manifest.json. Старые FWC (7 требований, 22 сценария, 17 строк совместимости), AT-001…022 и FWAT (65 строк выполнения), Enterprise ONB (30 требований, 60 тестов) не заменены новыми FWD. Полный historical source archive прошивки не переносится.

## OpenSpec

Проверка фактически выполнена локально установленным OpenSpec CLI 2.4.1 в отдельном временном каталоге. База: исторический OpenSpec Firmware (docs.12), предыдущая совместная delta FWC/FWAT 0.16.0 и новая delta fw-enterprise-0170-discovery. Не выполнялось изменение реального рабочего checkout. Телеметрия и проверка обновлений CLI выключены.

```bash
openspec validate --all --strict --no-interactive
```

**Результат: 15 passed, 0 failed (15 items).** Включены 13 исходных элементов, прежний 0.16 change (FWC и FWAT), новая delta. См. openspec-validation.log. Это результат синтаксической/структурной проверки OpenSpec, не интеграция в неизвестный актуальный репозиторий. Повторить на FWD-00.

## Структурные проверки пакета

Автономный validator tools/validate-package.py проверяет полный набор SHA256SUMS, вложенные архивы, исходные immutable reference-файлы, структуру OpenSpec delta, уникальность и полный набор ID, совпадение сценариев GIVEN/WHEN/THEN с CSV, взаимные ссылки между матрицами, точные ONB/FWC/AT ID по исходным документам, начальные статусы и отсутствие новых hardware admission. Скрипт предназначен для повторной офлайн-проверки извлечённого архива.

| Объект | Количество | Начальное состояние |
|---|---:|---|
| FWD-R | 11 | NOT_STARTED |
| FWD-AC | 11 | NOT_RUN |
| FWD-TC | 32 | 30 NOT_RUN, 2 BLOCKED (HIL-only 26/32) |
| FWD-CMP | 22 | 21 NOT_RUN, 1 BLOCKED |
| FWD stages | 7 | открытые задачи, только аудит до начала реализации |

## Не проверено / сохраняется

- Нет актуального Git checkout Firmware/Enterprise для подтверждения исходников/активной версии, точного native wire protocol и текущих результатов FWC. Исторический профиль и тесты docs.12 — только справка, не текущая гарантия. FWD-00 обязан установить актуальное состояние и согласовать реальный контракт.
- Новые host/unit, target build, broker, Enterprise integration, HIL, power-loss, ресурсные и нагрузочные тесты не запускались: нет новой реализации в рамках данного задания. Для mixed тестов аппаратные части BLOCKED отдельно. Ни одно новое AC не принято.
- HW-01…11, FISH-FW-DEF-001…004, CFG-01, NET-01, FISH-DEF-MQTT-001, Enterprise Q-01…21 и все блокеры/результаты actual repo сохраняются без изменения статуса. Никакого физического допуска, обновления прошивки на стенде или новой политики управления.
- Предлагаемые проектные решения (persistent ID/generation, metadata schema, publish triggers, non-retain/coalescing, freshness evidence, placement in independent Firmware roadmap) должны быть согласованы после аудита. Не считать согласованным wire-contract.
