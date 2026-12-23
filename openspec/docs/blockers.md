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

## FISH-FW-DEF-002 — MQTT recovery crash (P1, OPEN / DEFERRED)
2026-12-22: ASA network interruption caused Online true -> false, transitions 1 -> 2; recovery accompanied by Exception 29, EPC 4000df64, EXCVADDR 00000000, uptime reset. Sampled minimum heap 10896 B. Root cause unknown. User approved deferral; development may continue, production blocked. Investigate in FW-0.8.0 and requalify in FW-0.12.0. Preserve matching ELF and Status 12 locally. No claim of successful recovery.

## FISH-FW-DEF-001 — GPIO2 Boot & Reset Transient (P0 OPEN)
User observed brief LED flash on USB reconnection and Restart 1. POWER1 OFF after boot does not prove absence of electrical pulses. Polarity, duration and cause unmeasured. Stage 05 instrumented qualification and independent interlock required. No motor connection.

- FISH-FW-DEF-003: HX711 initialization failure after Stage 04b; recovered with diagnostic build, boots 46-49 successful, calibration retained. Root cause unknown; OPEN / DEFERRED to FW-0.5.0.

FW-0.4.0 acceptance: boots 51/52 passed HX711 acquisition and retained calibration. DEF-003 remains deferred, not resolved.
