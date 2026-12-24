# Stage 05a — Calibration Audit

2026-12-24. Static audit of HX711 driver reconstructed from source archive and patches through 04d-fix01. No firmware changes.

## Findings

| ID | Evidence in xsns_34_hx711.ino | Risk |
|---|---|---|
| CAL-01 | HxCommand case 2 changes reference/precision, scale and offset before success | Partial configuration on failure |
| CAL-02 | HX_CAL_DONE integer division; HX_CAL_FINISH uses result as divisor | Zero factor |
| CAL-03 | Signed weight clamped before native calibration state machine | Negative raw baseline loses information |
| CAL-04 | strtol without end pointer; cases 2–5,10–12 lack complete bounds | Invalid input |
| CAL-05 | No explicit cancel in native calibration commands | No transactional cancellation |
| CAL-06 | Runtime timeout frees Hx; settings already changed by case 2 | Partial configuration |
| CAL-07 | HxTareInit uses zero user tare as auto-tare sentinel | Cannot represent fixed zero independently |
| CAL-08 | HX_CAL_RESET/FIRST/DONE compare weight to last_weight +100 | Not a stable sample window |

These are static findings, not confirmed hardware failures. Prior failed automatic calibration root cause remains unknown.

## Current conversion

```mermaid
flowchart TD
 A[10 ADC samples] --> B[Trimmed mean times precision]
 B --> C[Subtract offset]
 C --> D[Divide by scale]
 D --> E[Signed Fish grams]
 D --> F[Clamp negative to zero]
 F --> G[Native calibration or telemetry]
```

Native raw = raw_absolute / scale; fixed offset = user_tare * scale. Native calibration uses scale=1 and offset=0. Candidate design must use signed raw counts, not clamped grams, with widened intermediate arithmetic and explicit bounds. Preserve native settings representation until compatibility is verified; zero fixed tare needs explicit design decision.

## Proposed transaction

```mermaid
stateDiagram-v2
 [*] --> Idle
 Idle --> WaitZero
 WaitZero --> WaitReference: Stable raw zero
 WaitReference --> Validate: Stable raw reference
 Validate --> Ready: Valid candidate
 Ready --> Complete: Explicit commit
 WaitZero --> Failed: Timeout or fault
 WaitReference --> Failed: Timeout or fault
 Validate --> Failed: Invalid
 Ready --> Cancelled: Cancel
```

Candidate factor = (referenceRaw - zeroRaw) / referenceGrams, with precision convention held constant. Reject zero/negative factor, invalid reference and unrepresentable offset. Polarity reversal is not supported until explicitly designed. Raw stability must not depend on existing valid gram calibration. No implicit tare, no motor actuation. Cancellation and fault leave confirmed settings unchanged. Persistence atomicity requires separate verification in 05e.

## Next stages
05b validation and checked arithmetic; 05c state machine; 05d capture; 05e persistence; 05f regression. AT-008 and AT-016 expanded, no new IDs. Hardware smoke <=15 min per stage. 04d full regression remains deferred; 04d-fix01 hardware smoke unconfirmed. All blockers retained. No target build or OpenSpec CLI run for this audit.
