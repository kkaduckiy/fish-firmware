# FW 0.5.0 — Stage 06b — Fault Classification & Error Codes

Standalone C++11 diagnostic classifier; no XSNS34 integration or actuator permission yet. Baseline: supplied source archive plus 06a-fix01. Existing Sensor34 102 reason values unchanged. No persistent classifier state; host Result 6 bytes.

## Contract

| Bit | Mask | Meaning |
|---:|---:|---|
|0|1|Unavailable / unknown validation reason|
|1|2|Stale|
|2|4|Startup timeout|
|3|8|Runtime timeout|
|4|16|Negative ADC rail|
|5|32|Positive ADC rail|
|6|64|Underload|
|7|128|Overload|
|8|256|Invalid range configuration|
|9|512|Invalid calibration|
|10|1024|Diagnostic injection|

Flags combine independently except legacy validation supplies only one reason. Timeout does not prove physical disconnect. Rail evidence must be supplied by future prefilter detector. No thresholds changed. State priority: hard fault > calibrating > initializing > remaining fault > stable ready / unstable recovering. Unavailable and invalid calibration are expected during initialization/calibration but remain visible and invalidate result. Unstable fresh weight can be valid. Ready is diagnostic only, not authorization. Recovering here is provisional instantaneous classification, not qualified recovery history (06e).

```mermaid
flowchart TD
 A[Typed evidence] --> B[Combine flags]
 B --> C[State priority]
 C --> D[Flags / State / Valid / Stable]
 D -. future 06c-06e .-> E[Qualified runtime diagnostics]
 E -. future 07 .-> F[Supervisor]
```

## Tests
18 HX host suites compiled and executed with C++11, warnings as errors and UBSan. New test exhaustively covers 6 legacy reasons × 512 boolean combinations = 3072. No target build, driver dispatch, physical rail, or HIL tested. No new console command. Manual test 0 minutes; no flash required for standalone header. OpenSpec strict validation on user machine pending. AT-001/002/003/016 remain open; all hardware blockers retained. Next 06c integrates timeout and stale evidence with read-only diagnostics. Timing and recovery policy unchanged.
