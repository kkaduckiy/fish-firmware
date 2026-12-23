# FW-0.5.0 Stage 01 — HX711 Architecture Audit

## Evidence and scope
Source inspected: fish-firmware-current-source.zip, tasmota/tasmota_xsns_sensor/xsns_34_hx711.ino (archive predates FW-0.4.0); Stage04b-fix01 diagnostic patch inspected separately. Final Boot 53: FishVersion 0.4.0, HX711 349 g, Ref 50, Cal 400, Prec 1, Max 20000, Tare -211, heap 14344 B, minimum 14288 B, Fish state 73 B, init log interval 390 ms. PhysicalActuation false, SafetyQualified false. No new firmware tests in this stage.

## Findings
- Xsns34 (lines 685–730): init only when uptime == 2; no retry after allocation or readiness failure. Commands and JSON require non-null Hx. Consistent with DEF-003 but not proof of cause.
- HxInit (378–429): calloc, configure GPIO, readiness wait 8 * 120 ms, initialize settings/tare, discard one HxRead result. Failed readiness frees state. The diagnostic patch adds logs only.
- HxIsReady/HxRead (145–200): polling with yield; normal timeout 120 ms; signed 24-bit sample -1 collides with error sentinel. Yield does not guarantee Fish tick deadline.
- HxEvery100mSecond (431 onward): 10 successful samples, sort, discard two at each end, average six, convert to grams, clamp negative weight to zero. No timestamp or validity flag; stale data can remain visible. Nominal window 1 s, not guaranteed.
- HxWeight (374): no null guard or freshness; zero can also indicate calibration. Do not use as a safety contract.
- HxCommand (260 onward): settings mutations and calibration state machine; Sensor34 5 input is kg despite header comment, output Max is grams. Auto calibration uses >100 count/weight transitions; 50 g failure cause not proven. Calibration failure may mutate tare; review transactional rollback. Max is not a demonstrated overload interlock.
- Hx_t: estimated 84 bytes on 32-bit ESP8266 ABI (not measured), plus allocator overhead. No new allocation budget approved.

## Proposed contract (to validate before implementation)
Single owner XSNS34, read-only snapshot for Fish; no second GPIO reader. Signed grams, raw ADC, sequence, monotonic timestamp of completed valid window, state and reason. Separate readiness from measurement validity; INITIALIZING, READY, OFFLINE, FAULT, CALIBRATING. Zero is a valid measurement only with valid flag. Reject stale, incomplete, uncalibrated or out-of-range data; preserve signed diagnostic data. No automatic motor restart. No physical actuation in this release. Retain native settings and telemetry compatibility. Retry with bounded nonblocking state machine; avoid busy waits in Fish path. Thresholds and retry intervals provisional until hardware evidence. Preserve calibration on failed init; do not auto-tare loaded hopper during recovery. Use actual rated load cell capacity, not generic Max=20000.

```mermaid
flowchart TD
  A[Load cell] --> B[HX711]
  B --> C[XSNS34 single owner]
  C --> D[Validated snapshot]
  D --> E[Fish Weight Service]
  E --> F[Safety Controller]
  F --> G[Virtual dosing only]
  E --> H[Telemetry and OLED]
```

## Next stages
02 lifecycle and recovery; 03 acquisition; 04 validation; 05 calibration; 06 faults; 07 supervisor integration; 08 hardware regression; 09 acceptance. Existing four OpenSpec requirements remain authoritative; no implementation checkbox closed. DEF-001, DEF-002, DEF-003 and all hardware blockers remain open. No source modifications in Stage 01.
