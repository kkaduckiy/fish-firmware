# Partial implementation evidence
Upstream archive SHA256 cc4aa07afff6013442b515762d3d8dc5e6ceffaa90fcc547938202a44497e53f verified. XDRV 97 has dispatcher slots for function and ID; no corresponding driver filename in archive. Host reference copied unchanged from Fish 0.14.0, outside PlatformIO source tree. Host tests 16/16 and process tests 2/2 pass; diagnostic state test passes C++11. Wire parser is private host fixture, not production MQTT protocol. Host core uses C++17 optional/from_chars, dynamic vectors and POSIX host store; not linked into ESP8266. Diagnostic adapter is deliberately not the execution supervisor. No actuator, no MQTT ingress, no safety approval. Local template overlay documented, not applied to private configuration. Target build, actual driver dispatch, memory, reset, reconnect, hardware and all blockers remain pending. No claim of release completion.

## Stage 01–05 target evidence (2026-12-22, user console)
XDRV97 registered; five commands returned expected JSON. Ticks 37 -> 98 over 61 s. State 12 B, heap 16432 -> 16464 B, sampled minimum 16408 B. ProgramSize 729 KiB, UfsSize 2024 KiB, TLS handshake 1117 ms, MQTT count 1, HX711 0.099 -> 0.299 kg, POWER1 OFF. SH1106 initialized; visual output not independently verified. Short observation only (110 s uptime); not a safety or endurance qualification.

## Stage 06 lifecycle subset
C++11 fixed-size lifecycle state, host test 16 B; combined state expected 28 B on target. Boot blocked, monotonic wrap handling, sticky clock fault, sampled MQTT transitions, no physical or logical ON path. Host reference tests 16/16 and process tests 2/2 rerun successfully. CoreIntegrated remains false because execution engine, durable receipts, authorization and journal are not integrated. LifecycleIntegrated true identifies this subset. Target build, reset/reconnect and final acceptance pending. All hardware blockers unchanged.

## Stage 06–07 target evidence
Stage 06: build 2026-12-22 11:31:45, state 28 B, ProgramSize 730 KiB, sampled heap minimum 15488 B; reset blocked, ticks 16 -> 88, elapsed 15624 -> 87696 ms. TLS, HX711, filesystem regression checks passed. Stage 07: offline detection passed; recovery without reset FAILED (Exception 29). Deferred by user; see FISH-FW-DEF-002. Physical safety remains unqualified.

## Stage 08a
Fixed-size isolated virtual duration fixture and host tests. No target command ingress or GPIO integration. This is not the full reference Supervisor and does not implement authority, receipts, journal or persistence. Task 3.2 remains open.


Stage 08b: host virtual HAL assertions and lifecycle regression; target build pending. ExecutionIntegrated indicates object wiring only; CoreIntegrated remains false.

## Stage 08c
Host C++11 diagnostic policy test covers invalid lifecycle, concurrent start, deadline, repeat, stop, lifecycle loss, sticky clock fault and wrap. Target compilation and hardware verification pending. No claim of production core integration.

## Stage 08 target evidence / Stage 09 host regression
2026-12-22 build 19:40:53: IDLE, RUNNING, COMPLETED, repeated start accepted, concurrent start rejected, INTERRUPTED verified on TTGO. POWER1 OFF at sampled times; POWER2 ON accepted. StateBytes 40, final heap 15968, TLS 1101 ms, HX711 0.350 kg, UfsSize 2024. Exact duration and continuous GPIO isolation not measured. OpenSpec CLI result not supplied.
Stage 09 host: reference 16 unit and 2 process scenarios passed; embedded lifecycle, virtual execution, policy and 100-cycle runner passed. Target runner, reset and long-duration tests pending. No hardware blockers removed.

## Stage 09 target / Stage 10 acceptance (2026-12-22)
Build 20:48:21; runner PASS 100/100, elapsed 505890 ms, max duration 4061 ms, runner min heap 15872 B, global sampled min 15424 B, state 64 B. Concurrent runner and manual start rejected; cancellation INTERRUPTED. Software restart BootCount 30 -> 31, IDLE and no observed resume; pre-reset RUNNING response absent. POWER1 OFF at sampled points only. TLS 1103/1098 ms, HX711 0.350 kg, SH1106 initialized, POWER2 ON accepted, UfsSize 2024, ProgramSize 731. No unexpected restart observed during runner. Host suite rerun successfully; see fish/releases/0.3.0/host-tests.txt. Diagnostic development acceptance only; strict CLI, clean profile reproduction, full core integration and recovery remain open.
