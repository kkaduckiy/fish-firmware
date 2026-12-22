# FW 0.3.0 profile overlay
In local user_config_override.h, before final guard, add:
```cpp
#undef USER_TEMPLATE
#define USER_TEMPLATE "{\"NAME\":\"TTGO T12\",\"GPIO\":[5730,2176,256,2208,608,640,0,0,32,34,33,0,0,0],\"FLAG\":0,\"BASE\":18}"
#define USE_FISH_SUPERVISOR
```
Preserve local TLS CA, credentials, display descriptor and PlatformIO environment. Do not commit credentials. Runtime template must be checked separately; do not erase flash. POWER1 is LED only; POWER2 display. No motor.
