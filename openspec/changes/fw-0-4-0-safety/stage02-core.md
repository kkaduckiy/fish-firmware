# Stage 02 — Diagnostic gate

The stateless gate clears bit 0, preserving other requested bits. It has no arm API, no allocation and no saved state. It is compiled only for ESP8266 with USE_FISH_SUPERVISOR. The build flag is reserved for the fixed TTGO profile; arbitrary GPIO remapping is not qualified.

```mermaid
flowchart TD
 A[POWER request] --> B[Command gate]
 B --> C[SetDevicePower]
 D[Boot or internal request] --> C
 C --> E[Clear bit 0 before delay and after ALWAYS_ON]
 E --> F[Normal Tasmota output path]
 F --> G[POWER1 denied; other bits retained by gate]
```

Boot normalization follows feedback and clears pulse timer 1. Command gate rejects POWER1 changes and clears its blink mask. Other Tasmota policies can still affect other channels. This does not cover ROM, GpioInit, direct GPIO writes or arbitrary configuration. No physical qualification, no STOP latch yet. Motor remains disconnected. FishVersion stays 0.3.0 until release acceptance.

Host fixture checks 65536 masks, idempotence and channel isolation. Target checks: POWER1 ON, TOGGLE, BLINK remain OFF; POWER2 ON/OFF works; warm/cold reset; virtual test still works. Scope trace required to prove physical levels. All blockers remain open.
