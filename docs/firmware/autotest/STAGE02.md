# Autotest synchronization — Stage 02
Baseline: source archive FW0.5.0 and docs.8. No firmware changes.
Apply patch with git apply --check, then git apply. Run openspec validate --all --strict.
From fish/hil with existing .venv and .env:
```powershell
python -m pytest -v
python runner.py smoke
python runner.py regression --confirm-disconnected --stress --build ../../.pio/build/fish-esp8266-ttgo-t12/firmware.bin
```
Motor physically disconnected; 350 g reference; no parallel operators. Manual participation estimated 8 minutes; automated regression up to 70 minutes. Send artifacts ZIP. Local lock only; stale lock must be removed only after verifying no owner and no active run. HTTP on isolated network only. Do not send .env.


## Autotest synchronization / docs.9
AT-001/002/003/010 IMPLEMENTING. Source archive contains baseline HIL with .env; previous extended runner absent. Historical 04d-fix01 100/100 reported in prior review; not current build acceptance. New host run: 13 Python tests PASS; C++ boundary test UBSan PASS (251 delays, wrap, repeated reads, manual expiry). HIL current build NOT_RUN. Stress polling 250 ms pause, local lock, JUnit/Allure JSON and optional local build SHA-256 implemented. Exact phase/boundary coverage, serial raw logs, commit identity, cancellation verification and Allure rendering pending. All hardware blockers unchanged.
