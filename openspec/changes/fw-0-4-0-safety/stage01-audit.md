# FW-0.4.0 / Stage 01 — source audit

Baseline: fish-firmware-current-source.zip, diagnostic FW-0.3.0. Motor disconnected.

## Findings
- `tasmota.ino:733–773`: GpioInit, PRE_INIT, SetPowerOnState, WifiConnect, INIT. A gate initialized only at FUNC_INIT is too late.
- `support_tasmota.ino:426–500`: warm reset reads Settings->power; with save_state false it skips SetDevicePower. ESP8266 feedback then reads GPIO and XORs inversion, potentially restoring logical ON. This is a plausible explanation, not a measured root cause.
- `settings.ino:57,75–93,374–377`: RTC power is copied from Settings on initialization; RTC load reads memory. No direct RTC power restoration was found in the inspected boot path. SettingsSave stores zero when save_state is disabled.
- `support_tasmota.ino:253–365`: SetDevicePower can defer output, override power with ALWAYS_ON, signal drivers, then write GPIO. A mask only at entry can be overridden. Blink and delayed power call this function too (1193,1331).
- `support_tasmota.ino:696ff`: ExecuteCommandPower handles ON/OFF/TOGGLE/BLINK, lock, pulse timers and interlock. A command-only filter cannot cover boot or internal writes.
- `support_tasmota.ino:2220–2244`: ESP32 early relay initialization does not cover ESP8266; cold boot delay branch writes OFF only if configured.
- `xdrv_97_fish.ino`: current Fish lifecycle initializes at FUNC_INIT and virtual execution never drives GPIO. Existing FishStatus is not proof of physical output safety.

## Stage 02 contract
For the fixed TTGO profile, POWER1 remains denied regardless of command source, saved state or reset. No arm or physical ON API in this release stage. Preserve POWER2 and all other bits. Normalize effective state before publication and at final output boundary, including ALWAYS_ON and delayed paths. Initialize OFF before normal boot power restoration; inspect direct GPIO paths separately. No promise about ROM/reset interval. Verify GPIO2 active-low mapping and boot strap with instrumentation. Do not change unrelated profiles. No automatic resume.

## Acceptance
Host tests: mask bit zero for all inputs, preserve other bits, boot defaults deny. Target: POWER1 ON/TOGGLE/BLINK cannot energize indicator after gate; POWER2 still works; warm/cold resets; compare logical state and measured GPIO. Stage 03: STOP first assertion inhibits, debounce release, latch stays until explicit safe reset policy; latency measured, not inferred from tick. Stage 04: enumerate WebUI/MQTT/buttons/timers/config changes/direct writes. Stage 05: hardware interlock and reset/brownout/watchdog measurements. All HW blockers remain open. No motor connection.

Stage 01 source findings are partial: no exhaustive driver call graph or GPIO trace yet. No target firmware changes in this patch.
