# Stage 04a — Command bypass protection

Diagnostic profile only. Motor disconnected. Stage 02 masks POWER1 at ExecuteCommandPower and SetDevicePower (including ALWAYS_ON). TimedPower schedules power commands; target coverage pending. Module/Template/Gpio can change channel mapping; WebUI saves bypass command handlers. This patch denies these mutations while retaining read-only queries. GPIO query modes without index or JSON remain available. Module and Template with any payload are denied deliberately. WebUI save returns HTTP 403. No changes to POWER2.

Remaining paths: configuration restore/upload, reset/defaults, OTA, boot fallback, other settings and direct GPIO writers. No claim of exhaustive protection. Hardware interlock and reset transient remain open. No motor connection.

Acceptance: compile target, query Module/Template/Gpio, attempt same-value writes (no destructive remap), check rejection, verify WebUI save 403, POWER1 remains OFF and POWER2 toggles. Repeat after FishFaultReset. Stage 03b isolated short operation interruption remains pending.
