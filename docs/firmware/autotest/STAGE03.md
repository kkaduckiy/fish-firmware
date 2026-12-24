# Autotest Stage 03 — Smoke profiles

Baseline: Autotest Stage 02 / docs.9. Smoke requires an empty platform (valid, stable 0–2 g); regression retains 348–352 g at entry and completion. No tare, calibration or firmware changes. Safety checks unchanged. The tolerance is a proposed test configuration, not a firmware requirement.

## Run after the current regression finishes

Archive the running test results first. From repository root: `git apply --check ../fish-autotest-stage03.patch`, then `git apply ../fish-autotest-stage03.patch`. In fish/hil activate the existing venv and run `python -m pytest -v` (25 expected). With motor physically disconnected, remove the load, wait for stability and run `task smoke`. Do not tare to force a pass. If it fails, retain the evidence. Restore the 350 g load only for a subsequent regression. Manual participation estimated 5 minutes.

## Evidence

25 Python tests passed locally; operator Stage02 reported 13/13 and Smoke PASS after the initial Weight baseline failure. Current long test RUNNING, no acceptance yet. No device requests were made in this stage. OpenSpec validation and HIL empty-platform smoke pending. AT-001/002/003/010 remain open; no hardware blockers changed.
