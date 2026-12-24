# Stage 05b — Calibration Validation

Pure C++11 candidate calculation, no driver integration or settings writes. Native fields verified in tasmota_types.h and xsns_34_hx711.ino from source archive: uint32 factor/reference, int32 tare/offset, uint8 precision, uint16 max kg; runtime scale is signed long on ESP8266.

```mermaid
flowchart TD
 A[Signed scaled ADC zero and loaded] --> B[Validate precision and reference]
 B --> C[Validate ADC bounds and positive delta]
 C --> D[Compute factor and native tare with int64]
 D --> E[Validate offset and native representation]
 E --> F[Return candidate only on success]
 E --> G[Reject without changing output]
```

Example: zero -84400, loaded 55600, reference 350 g, precision 1 gives factor 400, tare -211, offset -84400. Integer truncation matches native convention; quantization accuracy is not qualified. Zero native tare is rejected because it means automatic tare; reversed polarity is rejected. Reference must be positive and strictly below configured max, matching native reference command. Configured max is not a physical rating. Raw inputs are filtered signed ADC counts multiplied by precision. No stability capture, absolute conversion, command parsing, persistence or actuator integration yet. Existing unsafe native paths are not fixed by this standalone module.

Host test compiled with C++11, warnings as errors and UBSan; PASS. Target build and OpenSpec strict not run. No hardware test needed for isolated module. AT-008/016 remain open; 04d-fix01 smoke pending; all blockers retained. Next 05c state machine.
