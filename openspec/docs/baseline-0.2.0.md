# Baseline 0.1.0 / 0.2.0

Дата фиксации: 2026-12-22. Статус: прототип, не production.

## Источники и границы
- Tasmota-master(2).zip: SHA256 cc4aa07afff6013442b515762d3d8dc5e6ceffaa90fcc547938202a44497e53f (пересчитан). Upstream 16.1.0; commit bd5bd4dc1756d535a6bf105423d64cb9da8e1e8e сообщался ранее, не подтвержден Git metadata архива.
- Fish 0.14.0: firmware/supervisor/{supervisor.hpp,supervisor.cpp,wire.cpp}; исходники присутствуют. Ранее сообщалось о 16/16 host и 2/2 process тестах; здесь не перезапускались.
- Журналы пользователя и история аппаратной квалификации. Не все ранние журналы повторно проверены; результаты ниже являются ретроспективной фиксацией, не новой квалификацией.

## 0.1.0 — Architecture & Audit
1. Выбран native XDRV + переносимое C++ ядро, а не Scripter/Rules; повторное использование Fish Supervisor, Tasmota отвечает за сеть, TLS, периферию.
2. Один исполнительный канал, дозирование по времени и уменьшению массы бункера. POWER2 — виртуальный канал дисплея, сохраняется.
3. Суточный план хранится в LittleFS, A/B, три ближайшие точки в RAM; предварительный предел 1024 точки, не квалифицирован. Не догонять пропущенные кормления. Автономность 24 часа — требование, не результат.
4. MQTT fish/1 — целевой контракт, сверять с серверным кодом перед реализацией. Текущая интеграция только стандартная телеметрия Tasmota.
5. Safety gate, независимый STOP, запрет восстановления активной дозы после reset; физическое управление запрещено до квалификации.

## 0.2.0 — Custom Build: история
| Этап | Работа | Результат |
|---|---|---|
| 01 | Backup старой конфигурации | Выполнено по истории |
| 02–06 | PlatformIO env, LittleFS, сборка, flash erase, COM65 | Сборка и запуск; начальный restore не удался |
| 07.1–07.3 | Runtime template, Module 0, безопасные настройки | PASS прототип |
| 07.4–07.7 | HX711 ручная калибровка и restart | PASS; автоматическая калибровка FAIL |
| 07.8–07.11 | OLED, кнопки SINGLE/HOLD/CLEAR, backup | PASS по истории; независимый STOP не реализован |
| 08.1–08.7 | Удаление Scripter/Rules, повторный restore | PASS; Heap 13→23 KiB, ProgramSize 710→663 KiB |
| 08.8.1–09 | BearSSL, сборка TLS, flash | PASS; TLS без авторизации первоначально FAIL |
| 08.8.10–55 | Broker ingress, ASA, QTECH route, DNS, SAN | PASS локальная связность и openssl verify |
| 08.8.56–62 | NTP, CA trust anchor, сборка и flash | PASS |
| 08.8.63–71 | MQTT rc5, диагностика ACL, отдельный аккаунт | Причина авторизация; создан секрет и startup hook |
| 08.8.72–75 | ACL telemetry-only, compose env, recreate | PASS TLS и MQTT auth |
| 08.8.76–78 | Перезапуск broker | ESP reconnect PASS, Worker FAIL; короткий тест |
| 08.8.79–80 | Неверное DNS имя сертификата | PASS: BearSSL 56, MqttCount 0 |
| 08.8.81–83 | Возврат hostname, Worker restart | PASS; DNS cleanup не подтвержден |

## Hardware profile Prototype Rev.A
ESP8266EX 80 MHz, 4 MiB flash, board esp8266_4M2M, LittleFS. GPIO0 Option A3 (логическая опция), GPIO1 HX711 SCK, GPIO3 HX711 DAT, GPIO2 Relay_i1 (только LED, active low), GPIO4 SCL, GPIO5 SDA, GPIO12 Button1, GPIO13 Button3, GPIO14 Button2, GPIO15/16 резерв. OLED SH1106 128x64 I2C 0x3c. GPIO15/16 HX711 не заработал; GPIO1/3 конфликтуют с UART, SerialLog 0. Роли MENU/NEXT/STOP предложены, не утверждены как окончательные. Runtime template GPIO [5730,2176,256,2208,608,640,0,0,32,34,33,0,0,0], BASE 18, Module 0. Исходный USER_TEMPLATE отличается, требуется устранить drift.

PowerOnState 0; SetOption0 0; SetOption1 1; SetOption73 1; SetOption32 40; PulseTime1 0. POWER1 OFF, POWER2 ON после ручной настройки. POWER1 ранее восстановился ON после software restart; cold boot OFF. Не считать безопасным. Кнопки отвязаны от прямого управления; SINGLE ~500 ms непригоден как единственный STOP.

HX711: Ref50, Cal400, Max20000 g (Sensor34 5 20), Tare -211 (индивидуальный), WeightRes3. Проверки старой сборки: 50g→49g, 100→100, 200→200, 300→300; новая сборка 49–50g при 50g. Автокалибровка Sensor34 2 50 завершалась ошибкой; причина не установлена. Полный диапазон и точность не квалифицированы.

## Build
Environment fish-esp8266-ttgo-t12 extends env:tasmota-display; FIRMWARE_DISPLAYS; CODE_IMAGE_STR custom; lib_deps symlink://lib/lib_ssl/tls_mini. USE_HX711, USE_UFILESYS, USE_I2C, USE_UNIVERSAL_DISPLAY, USE_DISPLAY, USE_MQTT_TLS; undef USE_SCRIPT, USE_SCRIPT_FATFS, SUPPORT_MQTT_EVENT, USE_RULES, USE_FTP (эффект FTP не подтвержден). INCLUDE_LOCAL_CERT, OMIT_LETS_ENCRYPT_CERT, OMIT_AWS_CERT. Local CA headers должны быть воспроизводимыми. Не включать реальные credentials или .dmp в Git. OTA URL пуст, OTA не квалифицирована.
Последняя сборка: RAM 42760/81920 (52.2%), Flash 742565/1044464 (71.1%); runtime ProgramSize729 KiB, Free1316 KiB, Heap15–16 KiB TLS, UfsSize2024 KiB, free1992 KiB. TLS handshake 1098–1142 ms, ThunkStack4564–4580. MAX_PACKET_SIZE1200, keepalive30, socket timeout4. Длительная стабильность не доказана.

## Transport
TTGO 192.168.10.191 → QTECH 192.168.10.1 → ASA outside 192.168.10.2 → VLAN25 → Fish 192.168.25.121:8883. DNS 192.168.50.10 dnsmasq; mqtt.fish.home.arpa, прежний mqtt.fish.local. QTECH static route 192.168.25.0/24 via ASA. ASA OUTSIDE_IN TCP8883 и DNS UDP/TCP53 только от TTGO; identity NAT mappex/outside для пары server/controller. Persistence ASA/QTECH не подтверждена. Не публиковать MQTT в интернет.
Mosquitto 2.0.22 TLS1.2, allow_anonymous false, max_packet_size49152. SAN broker, mqtt.fish.local, mqtt.fish.home.arpa, IP192.168.25.121; CA Fish isolated MQTT CA. Broker cert valid 2026-12-21..2027-12-16; CA до 2027-12-19. SetOption103 ON, SetOption132 OFF. Проверка неверного hostname PASS; чужой CA не проверен.
Compose override: publish 192.168.25.121:8883:8883; transport + mqtt-ingress (non-internal bridge). DOCKER-USER FISH-MQTT allow source TTGO, drop others для original dst/port; persistence и обходные пути не квалифицированы. start.sh регенерирует password file, копирует ACL; optional TTGO_T12_01_PASSWORD из ignored env. Account fish_ttgo_t12_01 только write tele/FishTasmotaDev_190C8C/# и stat/FishTasmotaDev_190C8C/#; нет прав управления. Не расширять ACL до safety gate. Worker virtual-only. Серверный reconnect дефект подтвержден, workaround restart worker.

## Evidence latest
2026-12-22 02:28:31 TLS connected 1134 ms; 02:28:41 Heap16, MqttCount1, POWER1 OFF, POWER2 ON. Worker после ручного restart healthy. Негативный hostname 02:26:18/29/50 error56. Reconnect 02:23:36 MqttCount2, Heap15, uptime не сброшен. Полный 24h тест не предоставлен.
