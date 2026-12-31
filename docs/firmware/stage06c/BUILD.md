# FW 0.5.0 / Stage 06c — сборка ESP8266

**Build PASS**, 2026-12-31 08:14:35 UTC. Установка образа, OTA и HIL — **NOT_RUN**. Следующий шаг при отдельном допуске стенда — [сценарий Sensor34 113](SENSOR34_113_CHECK.md).

| Поле | Значение |
|---|---|
| Исходный репозиторий | Ubuntu WSL, `/mnt/d/fish/fish-firmware`, ветка `fish` |
| Коммит сборки | `d0abdc9fda5861364be9a33296eb89b79827cabe` — `tech[FW-0.5.0]: Stage 06c. Sensor Disconnect & Stale Detection` |
| Версия разработки / runtime | Fish FW **0.5.0 Stage 06c** / `FishVersion` **0.4.0**, Tasmota **16.1.0** |
| Цель PlatformIO | `fish-esp8266-ttgo-t12`, board `esp8266_4M2M`, TTGO T12 ESP8266 v1.4, 80 МГц, LittleFS |
| Инструменты | Ubuntu WSL x86_64, PlatformIO Core 6.2.0, Tasmota Espressif 8266 2026.12.0, framework Arduino ESP8266 2.8.0, Xtensa 15.3.0+20261030, esptoolpy 5.7.0 |
| Команда | `python -m platformio run -e fish-esp8266-ttgo-t12 -j 6` |
| Ресурсы | RAM 43 232 / 81 920 Б (52,8%), flash 746 625 / 1 044 464 Б (71,5%), static IRAM 30 104 Б (91,9%) |
| RAW BIN | [firmware.bin](../../../build_output/stage06c-d0abdc9fd/firmware.bin), 750 784 Б, SHA-256 `2f9f00fcb1a7c9a672aec2fc3c69fdd4ed17743563bc4290675ca184703bf324` |
| ELF | [firmware.elf](../../../build_output/stage06c-d0abdc9fd/firmware.elf), 1 646 624 Б, SHA-256 `6c89c43cc459825f32eb28d97dd8aa9b260005d46d71075b6aa780fd8336bd06` |

Исходники для компиляции извлечены через `git archive` из полного коммита во временный нативный каталог Ubuntu. Это устранило задержку анализа зависимостей на файловой системе диска D:. Использованы [штатный профиль](../../../platformio_override.ini), [Fish override](../../../tasmota/user_config_override.h) и локальные исключённые из Git входы сборки `platformio_tasmota_cenv.ini`, `local_ca_data.h`, `local_ca_descriptor.h`. Локальные файлы сверены побайтно при переносе. Версия 6.1.19 была отклонена платформой, успешный прогон выполнен с Core 6.2.0.

SHA-256 опубликованного RAW BIN совпал с исходным артефактом Ubuntu. В образе статически найдены поля `FishHxHealth` и `StartupTimeouts`. Runtime-поведение команды предстоит проверить по сценарию. Накопленные результаты ревью и исторические артефакты относятся к своим образам. HW-07 / FISH-FW-DEF-001 остаётся **OPEN P0**, POWER2 используется для OLED. [Реестр](../BLOCKERS.md).
