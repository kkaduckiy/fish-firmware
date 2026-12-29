# Матрица совместимости — Fish Firmware × Enterprise 0.17.0

**PROPOSED / NOT_RUN**, source links и подробные строки в `compatibility-matrix.csv`. Никакого изменения hardware admission. Observed/log ≠ current build/hardware evidence. FWD-CMP не заменяет CMP-01…17 из 0.16.0. Все unknown/profile-specific ограничения сохраняются.

| ID | Профиль / область | Функция | Предлагаемый контракт | Статус/ограничение |
|---|---|---|---|---|
| FWD-CMP-01 | Legacy standard Tasmota | Passive STATE/SENSOR/INFO/LWT | Exact accepted FullTopic/categories, fresh STATE/SENSOR, ancillary INFO/LWT | PASSIVE OBSERVATION ONLY; NOT_RUN |
| FWD-CMP-02 | Legacy shared login or unassigned | Ownership and auto registration | Only permitted isolated pending candidate; SYSTEM review if unassigned, shared login not proof | TRUSTED_AUTO_BLOCKED; NOT_RUN |
| FWD-CMP-03 | Legacy retained snapshots | Retain/LWT/online | Retained/LWT not fresh online or auto; distinguish delivery and verified freshness | TRUSTED_AUTO_BLOCKED; NOT_RUN |
| FWD-CMP-04 | TTGO T12 ESP8266 prototype | POWER roles + HX711/OLED | POWER1 LED/test actuator, POWER2 OLED; calibrated vs raw if approved profile | CANDIDATE OBSERVATION ONLY; NOT_RUN |
| FWD-CMP-05 | Sonoff 4CH PRO / similar | Logical channel profile | One controller; 4 logical only for verified actual profile, no default concurrency | PROFILE / HIL BLOCKED; NOT_RUN |
| FWD-CMP-06 | ESP32/ESP8266 unknown | Model/build/role data | Unknown fields, actual supported adapter only; no guessed count/limits | TRUSTED_AUTO_BLOCKED; NOT_RUN |
| FWD-CMP-07 | Fish native proposed | Stable ID claim | Persist opaque stable ID across boot/reconnect/IP/OTA; topic not identity proof | PROOF PENDING; NOT_RUN |
| FWD-CMP-08 | Fish native proposed | Reset and identity generation | Explicit reset/replacement/generation and conflict review; no silent rebind | TRUSTED_AUTO_BLOCKED ON CONFLICT; NOT_RUN |
| FWD-CMP-09 | Fish native proposed | Identity storage | Atomic versioned record, no-op wear, corruption explicit, no impact existing config/calibration | PERSISTENCE / HIL BLOCKED; NOT_RUN |
| FWD-CMP-10 | Fish native proposed | Versioned metadata schema | Allowlisted ID/build/board/roles/sensors/display/declared features/period/groups; bounded unknowns | CONTRACT PENDING; NOT_RUN |
| FWD-CMP-11 | All profile variants | Privacy / bounded payload | No secret or raw full diagnostic/network dump; bounded strings/arrays/queue | NO NEW ADMISSION; NOT_RUN |
| FWD-CMP-12 | Fish native proposed | Connect/change announcement | Passive, eligible MQTT ready and effective change; coalesce, no-op and reconnect bounded | CONTRACT PENDING; NOT_RUN |
| FWD-CMP-13 | Fish native proposed | Session & replay | Independent boot/session/identity generations, time quality, fresh proof or blocked | TRUSTED_AUTO_BLOCKED UNTIL VERIFIED; NOT_RUN |
| FWD-CMP-14 | Provisioned exact route | Trusted binding / clone conflict | Approved exclusive route/principal or separately agreed native enrollment proof; claimed ID only not proof | TRUSTED_AUTO_BLOCKED UNTIL VERIFIED; NOT_RUN |
| FWD-CMP-15 | All MQTT configurations | TLS/CA/source credentials | Use existing secure config; approved exact route, no fallback shared identity or broad ACL | NO NEW RIGHTS; NOT_RUN |
| FWD-CMP-16 | All devices and registration modes | No registration command / physical effect | No discovery-originated writes, relay/plan/OTA or MON-12 permission; existing safety unchanged | NO PHYSICAL ADMISSION; NOT_RUN |
| FWD-CMP-17 | All actual targets | Nonblocking scheduler/safety/resources | Bounded reports, STOP/plan/HX711/OLED/relay independence, measured flash/heap/cycle budget | HIL BLOCKED; NOT_RUN |
| FWD-CMP-18 | Previous Enterprise 0.16 and all profiles | Existing telemetry / publication configuration | No change FWC semantics; event ≠ periodic; config readback/ACK/persisted separate, MON-11 S/T/retention independent | REMOTE_WRITE ADMISSION UNCHANGED; NOT_RUN |
| FWD-CMP-19 | Registered, archived, renamed or replaced | Identity reconciliation | Registered mapping wins; same authorized reconnect no recreate; rename/reset/archive review | NO AUTO REBIND; NOT_RUN |
| FWD-CMP-20 | Virtual / synthetic fixtures | Shared native/legacy contract and Enterprise integration | Disposable TLS broker, actual software stack if available, positive and negative fixtures with hashes | FIXTURE_ONLY; NOT_RUN |
| FWD-CMP-21 | Specific actual build/profile | Real device compatibility qualification | Separate approved HIL identity/reconnect/store/latency evidence only | HIL BLOCKED; BLOCKED |
| FWD-CMP-22 | Enterprise-only registry/control administration | Policy/modes/RBAC/assign/batch/audit/notify | Firmware emits report only; ownership/registration, mapping, RBAC, notification, retention are Enterprise responsibility | NO DEVICE SETTING; NOT_RUN |

Все 22 строки содержат связь с FWD requirement/test/ONB. Каждая реальная конфигурация получает отдельный exact profile/build/evidence row после теста; не подменять отсутствие HIL программным PASS. `BLOCKED` и `NOT_RUN` — разные причины, source classification не test outcome.
