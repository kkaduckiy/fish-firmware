# Fish FW-0.3.0 — Diagnostic Development Release

Date: 2026-12-22. Target: TTGO T12 ESP8266 v1.4.

## Acceptance
Diagnostic baseline accepted with limitations; production NO-GO. Stage 07 recovery failed and is deferred by user. Stage 08 functional and Stage 09 main regression passed on target. Stage 10 reconstructed OpenSpec and six patches, reran host suite. No target build or OpenSpec CLI run in acceptance environment.

## Evidence
100/100 operations, 505890 ms elapsed, 4061 ms maximum observed duration, 15872 B runner minimum heap, 15424 B global sampled minimum, 64 B state. ProgramSize 731, UfsSize 2024. POWER1 OFF at sampled points; no continuous GPIO measurement. Cancellation and concurrent rejection passed. Restart returned IDLE, but pre-reset RUNNING response missing.

## Audit and outstanding work
- AUD-030-01: hard limit is input validation, not independent cutoff.
- AUD-030-02: cooperative one-second tick; timing not qualified for physical dosing.
- AUD-030-03: standard command dispatch; retain telemetry-only MQTT ACL.
- AUD-030-04: CoreIntegrated=false; reference supervisor not linked into target.
- AUD-030-05: durable receipts, journal, authorization and persistence absent.
- CFG-01 and tasks 2.2, 3.2, 6.2 remain open. All hardware blockers retained. DEF-001 P0 and DEF-002 P1 deferred to 0.8.0 (DEF-001 target 0.4.0).

## Next release
FW-0.4.0: audit RTC restore, boot GPIO2 and all POWER1 paths; fail-closed gate; independent STOP and hardware interlock; preserve POWER2; verify cold/warm/watchdog/brownout with motor disconnected. Proposed 50 ms cooperative tick is not a safety guarantee.

## Local acceptance
Apply stage10 patch over stage09; run openspec validate --all --strict. No reflash needed: documentation and host evidence only. Preserve local firmware.bin, firmware.elf, configuration and source revision privately. Do not archive incomplete OpenSpec change.
