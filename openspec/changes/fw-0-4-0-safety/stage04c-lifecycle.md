# Stage 04c: diagnostic lifecycle protection

Block Reset, Upgrade/Upload commands and OtaUrl writes, WebUI reset/restore/upgrade and non-UFS upload callbacks. Backup, Restart 1 and USB flashing remain available. No changes to HX711 or boot GPIO initialization. UFS and other configuration mutation paths, watchdog/brownout and hardware interlock remain unqualified. Host regression: 16 supervisor, 2 process scenarios and all eight embedded fixtures passed. Target build and negative tests pending.
