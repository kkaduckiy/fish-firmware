# Roadmap — firmware independent of Tasmota/Fish Enterprise

Все будущие этапы — предлагаемый план, не выполненные работы.

## 0.1.0 — Architecture & Audit

01. Аудит исходников и границ ответственности

02. Выбор native XDRV и переносимого ядра

03. Модель плана 24h, три точки RAM, A/B

04. Реестр рисков и аппаратных блокеров

## 0.2.0 — Custom Build

01. Создать PlatformIO environment и воспроизводимый build

02. Квалифицировать OLED, HX711, кнопки и LittleFS

03. Оптимизировать RAM и исключить Scripter

04. Настроить TLS CA, DNS, broker ACL и reconnect

05. Зафиксировать baseline и незакрытые проверки

## 0.3.0 — Fish Supervisor

01. Аудит существующего C++ ядра, wire и host tests; определить свободный XDRV ID

02. Устранить drift шаблона и подготовить воспроизводимый профиль без секретов

03. Перенести ядро без дублирования серверного контракта; собрать host tests

04. Интегрировать lifecycle XDRV, неблокирующий tick и диагностический режим

05. Реализовать FishVersion, FishStatus, FishInfo, FishDiagnostics, FishMemory

06. Проверить reset, MQTT reconnect, heap и отсутствие физической активации

## 0.4.0 — Safety Controller

01. Проанализировать RTC restore, boot GPIO2 и все пути POWER1

02. Реализовать fail-closed gate и запрет resume после reset

03. Реализовать немедленный debounced STOP и latched fault

04. Исключить обход через WebUI, MQTT, buttons и timers

05. Проверить cold/warm/watchdog/brownout на LED и измерить GPIO; независимый hardware interlock

## 0.5.0 — HX711 Integration

01. Адаптер измерений без блокировки tick

02. Калибровка, tare, единицы граммы и индивидуальные коэффициенты

03. Фильтрация, stale/disconnect/overload detection

04. Проверить диапазон, повторяемость и ошибки калибровки

## 0.6.0 — Weight Dosing

01. Реализовать loss-in-weight по начальной и текущей массе

02. Ввести timeout, no-flow, overshoot, invalid weight и safe stop

03. Режим времени и режим массы через единый safety gate

04. Тестировать симуляцию, LED и только после допуска стенд с мотором

## 0.7.0 — FishDisplay

01. Экраны статуса, веса, сети, ближайшей точки и ошибки

02. Сохранить POWER2 и независимость POWER1

03. Меню и кнопки с приоритетом STOP

04. Проверить обновление OLED без блокировки и heap

## 0.8.0 — MQTT Integration

01. Сверить fish/1 wire с Fish Enterprise и версионировать контракт

02. Device identity, hello/heartbeat, plan/event/ack и идемпотентность

03. Ограничить размер сообщений 1200 bytes включая overhead; согласовать chunking

04. Проверить ACL deny, чужой CA, reconnect и firewall persistence

05. Не разрешать физические команды без safety gate и серверного допуска

## 0.9.0 — Offline Plan

01. Версионированный суточный план с целостностью и A/B

02. Хранить полный план в LittleFS и три ближайшие точки RAM

03. Проверить 100+ точек и предварительный предел 1024, измерить ресурсы

04. UTC/time validity, no catch-up, expiry и dedup

05. Проверить 24h offline, reboot и восстановление связи

## 0.10.0 — Persistence

01. Атомарная запись конфигурации, плана и журнала

02. CRC/version, recovery после power loss и износа flash

03. Durable execution IDs и запрет повторной дозы

04. Backup/restore и OTA recovery без потери safety state

## 0.11.0 — WebUI

01. Страницы статуса, калибровки, плана и диагностики

02. Валидация параметров, авторизация и отсутствие секретов в логах

03. Безопасное ручное управление только через gate

04. Проверить мобильный интерфейс и нагрузку RAM

## 0.12.0 — Hardware Qualification

01. Закрыть аппаратные блокеры по evidence matrix

02. 24h TLS/offline soak, reconnect stress и memory fragmentation

03. Испытать питание, GPIO, STOP, HX711 и реальную дозировку после допуска

04. OTA, rollback, backup, network security и regression

## 1.0.0 — Production Release

01. Проверить закрытие P0/P1 и обязательных hardware gates

02. Воспроизводимая сборка, checksum, release manifest и инструкция

03. Provisioning, ротация credentials/CA, эксплуатация и rollback

04. Финальная приёмка и архивирование OpenSpec

## Дополнение
Stage04e: документация и handoff; затем Stage05 Calibration. Длительные проверки через autotest; исходные release gates сохранены.
