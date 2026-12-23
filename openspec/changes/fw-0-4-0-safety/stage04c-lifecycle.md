# Stage 04c: diagnostic lifecycle protection

Block Reset, Upgrade/Upload commands and OtaUrl writes, WebUI reset/restore/upgrade and non-UFS upload callbacks. Backup, Restart 1 and USB flashing remain available. No changes to HX711 or boot GPIO initialization. UFS and other configuration mutation paths, watchdog/brownout and hardware interlock remain unqualified. Host regression: 16 supervisor, 2 process scenarios and all eight embedded fixtures passed. Target build and negative tests pending.

Target evidence: Boot 51 Power On and Boot 52 Software/System restart; OtaUrl read empty, write denied, Upgrade 1 and Reset 1 denied. HX711 348–349 g, Ref 50, Cal 400, Max 20000, Tare -211. POWER1 OFF, POWER2 ON, StopLatched true. WebUI checks operator-confirmed, no separate screenshots. Remaining paths unqualified.
