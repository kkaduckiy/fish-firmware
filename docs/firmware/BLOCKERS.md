# Реестр блокеров
| ID | Статус | Критерий закрытия | Релиз |
|---|---|---|---|
| HW-01 | PASS prototype | OLED SH1106 визуально работает | 0.2.0 |
| HW-02 | PASS prototype | Flash 4 MiB | 0.2.0 |
| HW-03 | PASS prototype | WiFi DNS NTP | 0.2.0 |
| HW-04 | PASS acquisition | HX711 acquisition; full range отдельно | 0.5.0 |
| HW-05 | PARTIAL | Финальная схема и pinout | 0.12.0 |
| HW-06 | PARTIAL | Автокалибровка или документированный manual workflow, полный диапазон | 0.5.0 |
| HW-07 / FISH-FW-DEF-001 | OPEN P0 | GPIO2 safe при cold/warm/watchdog/brownout; не возобновлять дозу | 0.4.0 |
| HW-08 | PARTIAL | Независимый STOP, debounce, измеренная latency, hardware interlock | 0.4.0 |
| HW-09 | PARTIAL | Чужой CA rejected, 24h soak, reconnect stress | 0.8.0/0.12.0 |
| HW-10 | PARTIAL | OTA rollback/recovery, LittleFS power-loss | 0.10.0/0.12.0 |
| HW-11 | PASS prototype | POWER2 отдельно от POWER1 | 0.2.0 |
| FISH-DEF-MQTT-001 | OPEN P1 server | Worker resubscribe без restart, regression | Enterprise 0.15.0 |
| CFG-01 | OPEN | USER_TEMPLATE source/runtime drift; reproducible CA/config | 0.3.0 |
| NET-01 | OPEN | Firewall persistence, ACL negative tests, DNS cleanup | 0.8.0 |

Никакой реальный мотор до закрытия safety blockers и аппаратного допуска. PASS prototype не означает production.

## Дополнения, не снимающие исходные блокеры
- FISH-FW-DEF-002 OPEN P1: MQTT Exception29, FW0.8.0/0.12.0, AT-007.
- FISH-FW-DEF-003 OPEN/DEFERRED: intermittent HX711 init, AT-014.
- FISH-FW-DEF-004 OPEN: 84/100 Error3; fix01 pending HIL, AT-001/002/003.
- HW-04: acquisition prototype PASS, full range and intermittent regression open AT-014/016.
- HW-07: наблюдался краткий импульс GPIO2; AT-009. HW-08: AT-011. HW-09: AT-005/007/012. HW-10: AT-013. HW-05: AT-021. CFG-01/NET-01: AT-017. Server defect: AT-018.
