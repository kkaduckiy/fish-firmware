# Firmware [autotest] — 0.17.0 discovery handoff

This document links new FWD-TC cases to the current AT registry; does not replace existing tests or issue new AT IDs, does not authorise real tests. All new software NOT_RUN; FWD-TC-26/32 only L5 BLOCKED, all mixed physical parts separate. Existing Firmware 0.16 autotest package included unchanged. Later separate targeted autotest proposal may be created after owner review.

| Test group | FWD cases | Existing candidate links (verify actual Git) |
|---|---|---|
| Audit / evidence / setup | 01–02,31 | AT-010, actual run manifest, no fake PASS |
| Stable ID / storage / upgrade | 03–08 | AT-006/008/013/016; host fault, write counters, L5 separately |
| Schema / profile / privacy | 09–14 | AT-002/010/014/015/016/021, golden & negative fixtures |
| Connect/change / session / binding | 15–20 | AT-002/007/012/018/022, disposable exact TLS, fake clock |
| No side effects / safety / load | 21–26 | AT-001/002/003/004/005/006/007/009/011/012/014/016/017/019/020/022 |
| Legacy / integration / regression | 27–32 | AT-007/010/017/018, existing FWC/FWAT and Enterprise ONB; real stack distinct from fixture |

Per-case traceability.csv is authoritative for proposed links. No runtime test performed in package. Shared synthetic fixture set with schema/contract/source hashes, exact profile/build if verified, allowed routes, expected decoded values and outcome, unknowns, no secrets; separate observed logs from generated. Validate real serializer/host modules, PIO build, disposable broker, actual Enterprise v0.17 if available, HIL only after separate authorization. Tags L0–L5; actual profile/build, resource/latency/flash/reconnect and state counters, no fake PASS. Long 30 min/24h/repeated cycles automation, normal CI excludes HIL, dry-run/lock/gates. Manual ≤15 min per stage. JUnit/Allure/native evidence/patch/report with exact commands separately; keep old failures and evidence. HIL blockers stay even after host/fixture PASS. Do not silently change existing AT statuses or defect ownership. Report actual prerequisites if real storage/Enterprise/HIL unavailable.
