# Stage 04b — Runtime bypass protection

Stage 04a target acceptance: Module and Template WebUI save rejected; console mutations rejected; Power1 ON/TOGGLE/BLINK and TimedPower1 remained OFF. POWER2 OFF/ON verified visually; delayed MQTT responses separated by 5.272 s.

Runtime audit: ExecuteCommandPower already masks channel 1 and clears its blink/pulse state. SetDevicePower masks both requested and global power, including after ALWAYS_ON expansion. CmndPowerOnState can change startup policy; CmndPulsetime can arm timers; CmndVRelay can alter topology; CmndSetoptionBase handles indexed and named options. Guard unsafe PowerOnState, PulseTime1, VRelay and SetOption0/73 writes. SetPulseTimer forces index 0 to zero even for internal callers. Other channels unchanged. Existing settings are not migrated by this patch.

Not exhaustive: direct GPIO writers, configuration restore/reset/OTA, boot transients, timer/button/group target coverage remain open. No independent hardware interlock. Motor disconnected. Target compilation and OpenSpec validation pending. No claim of physical safety.
