# Stage 05f — Calibration Regression

## Evidence
Stage05e operator log 2026-12-24: zero -84407, reference 55841, factor 400, tare -211, offset -84400. Commit accepted Phase4. Ref350 retained after Boot85; Boot82 before commit. Intermediate boots not documented. CAL-09 passed twice. Final 350g valid but Stable0 Span28; eventual stability pending. Heap 14344 -> 14344 -> 14408. Safety latch retained, physical actuation false.

## Implementation
Test-only change: hx_calibration_regression_test.cpp exercises 24 phase/fault/wrap combinations and 1000 simulated commit/new-object cycles. 17 HX host suites passed under C++11 UBSan. No driver or flash emulation. No new firmware commands or thresholds.

```mermaid
stateDiagram-v2
 Idle --> WaitZero
 WaitZero --> WaitReference
 WaitReference --> Ready
 Ready --> Completed
 WaitZero --> Failed
 WaitReference --> Failed
 Ready --> Failed
 WaitZero --> Cancelled
 WaitReference --> Cancelled
 Ready --> Cancelled
```

## Static audit and limitations
XSNS34 native HxCommand, automatic tare/calibration in HxEvery100mSecond, HxInit defaults and WebUI HandleHxAction are mutation paths. Active-session console gate and WebUI redirect are present; complete external Settings mutation audit not established. Commit checks precision/max and current stable sample, not all original settings or equivalence of current load to captured reference. Commands 108/109/110 do not enforce exact argument strings as 112 does. Record these for AT-016; no production qualification. SettingsSave(0) is void; restart retention of changed Reference only is evidenced. No power-loss atomicity proof. No physical actuator tests.

## Acceptance
Host regression PASS; hardware qualification remains open. No manual reflash for test-only patch. Preserve all 22 AT IDs and blockers. AT-008/016/005 receive outstanding scenarios; Stage06 may proceed without closing them.
