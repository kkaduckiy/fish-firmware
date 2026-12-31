# Current state — Fish FW 0.5.0

**2026-12-31. Последний принятый подэтап — FW 06c**, основной стендовый сценарий и StartupTimeout PASS. Целевая проверка Stale остаётся NOT_VERIFIED. HW-07 / FISH-FW-DEF-001 остаётся OPEN P0. FW 06d реализован, host 28/28 и ESP8266 build PASS. Целевая приёмка 06d остаётся NOT_RUN. [Результаты 06d](../../openspec/changes/fw-0-5-0-hx711/stage06d-saturation-range.md). [Результаты 06c](stage06c/SENSOR34_113_RESULT.md) · [OpenSpec 06d](../../openspec/changes/fw-0-5-0-hx711/design.md#stage-06d--adc-saturation-and-configured-range).

## История
2026-12-24. TTGO T12 ESP8266 v1.4, Tasmota 16.1.0, env fish-esp8266-ttgo-t12. Fish Enterprise 0.14.0. GPIO1 SCK, GPIO3 DAT, GPIO2 Relay_i1 (LED only), GPIO4 SCL, GPIO5 SDA, GPIO13 STOP, POWER2 OLED. Ref350 Cal400 Max20000 Tare−211; 350 г эталон. Не менять калибровку без необходимости.

0.3.0/0.4.0 diagnostic baselines; production NO-GO. 0.5.0 Stage01–03c функциональные проверки пройдены; 03d D отложен; 04a–c функционально приняты; 04d FAIL 84/100; fix01 host PASS по имеющемуся отчёту, hardware не подтверждён. Stage04e документационный. Следующий Stage05 Calibration после короткой проверки fix01; полная регрессия AT-001/002 остаётся открытой. Не архивировать незакрытый OpenSpec.

[Блокеры](BLOCKERS.md) · [Решения](DECISIONS.md) · [Roadmap](ROADMAP.md) · [Autotest](autotest/README.md).

Stage05a static calibration audit completed; findings CAL-01–08 in openspec/changes/fw-0-5-0-hx711/stage05a-calibration-audit.md. Next 05b checked validation. No firmware change; hardware smoke 04d-fix01 remains pending.

Stage05b: standalone checked calibration arithmetic implemented; host UBSan PASS. No runtime integration. Next 05c.

Stage05c: standalone session host UBSan PASS; AT-008/016 partial evidence only. Driver integration, persistence and HIL pending. Next 05d. All blockers retained.

Stage05d: diagnostic capture implementation; 16 HX host suites PASS, target build and HIL pending. AT-008/016 remain open; no commit, all blockers retained. docs.6.

Stage05e / docs.7: 05d hardware smoke accepted (candidate 400/-211, cancel retained Ref50; OpenSpec 13/13). Commit 112 implemented; native save request only, durability pending restart HIL. CAL-09 exact read-only 3 allowed. 16 HX host suites PASS. AT-008/016 remain open; power-loss and repeated writes deferred; all hardware blockers retained.

Stage05f / docs.8: Stage05e target boot and OpenSpec 13/13 confirmed by operator. Commit Ref50 -> 350, Cal400/Tare-211 unchanged; Boot82 -> 85 (intermediate boots not documented), Ref350 retained. CAL-09 read allowed and two writes rejected twice. Zero valid/stable; reloaded 350g valid but Stable0 Span28, eventual stability not observed. Heap 14344 before/after commit, final 14408. Host regression 17 suites PASS including 1024 session scenarios. No driver/flash simulation claimed. AT-008/016 remain open: changed factor/tare retention, power interruption, malformed command dispatch, physical loss, eventual stability; AT-005 repeated heap checks. All hardware blockers retained. Next Stage06 fault detection; no extra manual test for test-only patch.


## Autotest synchronization / docs.9
AT-001/002/003/010 IMPLEMENTING. Source archive contains baseline HIL with .env; previous extended runner absent. Historical 04d-fix01 100/100 reported in prior review; not current build acceptance. New host run: 13 Python tests PASS; C++ boundary test UBSan PASS (251 delays, wrap, repeated reads, manual expiry). HIL current build NOT_RUN. Stress polling 250 ms pause, local lock, JUnit/Allure JSON and optional local build SHA-256 implemented. Exact phase/boundary coverage, serial raw logs, commit identity, cancellation verification and Allure rendering pending. All hardware blockers unchanged.


Autotest Stage03 / docs.10: Smoke empty-platform profile; regression unchanged. Host 25/25 PASS; HIL pending.


Stage06a (Firmware audit, rebased on supplied source): FD-01..12; AT-001/002/003/016 add stale vs timeout, startup failure, ADC rails before filtering, read-only diagnostics and recovery without automatic restart. Existing autotest evidence and statuses retained; no new execution or closure. Next Firmware 06b.

Stage06b: standalone fault classifier, 18 HX host suites PASS (3072 classifier combinations). No driver integration or HIL; all blockers retained. Next 06c. Cumulative docs.11.
