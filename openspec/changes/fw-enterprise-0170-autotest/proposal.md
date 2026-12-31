# Change: fw-enterprise-0170-autotest

**Статус:** PROPOSED / NOT_STARTED. Владелец: Fish → Firmware [autotest]. Целевой Enterprise 0.17.0; не версия Firmware.

## Why

Контроллеры начнут передавать сведения для Device Discovery & Onboarding. Нужен воспроизводимый автоматизированный процесс проверки совместимости и безопасности, включая идентичность, роли, соединение, отсутствие управляющих команд и прежний контракт телеметрии. Firmware и Enterprise разрабатываются независимо, поэтому успех проверки fixture не равен готовности прошивки или сервера.

## What Changes

- Новая capability тестового процесса `fish-fw-enterprise-0170-autotest`, FWDA-R01…08 и FWDA-S01…16.
- План тестирования всех 32 FWD-TC, включая отдельные execution rows L0–L5; 11 AC, 22 CMP, 9 сквозных сценариев и 22 исторических AT-связи.
- Изоляция runner, real-code assertions, deterministic time/store, golden/negative fixtures, TLS MQTT, actual Enterprise if available, regression 0.16, automated soak, evidence.
- FWD product change из предыдущего пакета содержит **неизменные байты**, приложен для сверки и initial merge only if not present. FWDA не модифицирует product spec. Все согласованные FWAT и FWC остаются.
- Staged delivery FWDA-00…06 с явным подтверждением владельца на каждом шаге.

## Impact

Affected: existing Firmware autotest registry, test harness, host/unit and build jobs, disposable integration/test compose, sanitized fixtures, reports, OpenSpec docs. Exact paths from actual repo. No production FW/Enterprise runtime modifications, no hardware test admission, no automatic profile approval, no credentials or real network changes. Дефекты передавать владельцу соответствующего runtime, не менять его тайно ради PASS.
