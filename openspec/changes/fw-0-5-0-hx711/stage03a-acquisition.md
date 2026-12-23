# Stage 03a — explicit sample acquisition

Stage 02d hardware evidence: 100/100, Phase 4, minimum heap 13144 B, maximum recovery 6102 ms, 101 timeouts, 102 inits, weight 349 g, Cal 400, Ref 50, Tare -211. Physical fault and hardware blockers remain open.

Fish-only HxTryRead returns bool and writes raw on success. Existing zero-timeout readiness, recovery, filtering and clock pulses are retained. Decode signed 24-bit ADC without sentinel or implementation-defined conversion. Non-Fish HxRead unchanged. No new persistent state. Hardware acceptance pending; no claim of bounded GPIO pulse timing or complete weight validity.
