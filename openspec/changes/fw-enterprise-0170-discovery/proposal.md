# Fish Firmware — Enterprise 0.17.0 Discovery Compatibility

## Why

Enterprise 0.17.0 adds controlled device discovery and onboarding from allowed MQTT. Legacy Tasmota can be observed passively; native Fish needs a stable identifier, versioned discovery report and safe lifecycle behavior. Device claims are not ownership/physical proof. This is additive backlog, not a new Firmware release or permission to interrupt previous work.

## What Changes

- FWD-R01…11, FWD-TC-01…32, FWD-AC-01…11; audit, persistent opaque identity and reset/generation, versioned bounded capabilities, logical channel roles, passive MQTT connect/effective-change announcements, separate session/TTL and no stale replay, safety/resource regression and shared fixtures/handoff.
- Preserve FWC-R01…07, FWC-TC-01…22, CMP, FWAT, AT and previous MQTT publication/configuration semantics, safety and hardware blockers. Discovery reports do not set period, register hardware, enable control, or grant MON-12.
- Legacy Tasmota remains compatible via exact approved routes and observed metadata only. Verified source proof owned by Enterprise; unknown shared legacy/claimed identity remains review-only or blocked.
- No command handler, credential/ACL management, WiFi/OTA, relay/plan/weight mutations, arbitrary status query or physical admission; native wire/field names subject to audit/agreement. No automatic release version.

## Capabilities

### New Capabilities
- fish-fw-enterprise-0170-discovery: additive Firmware discovery capability supplement covering FWD-R01…11, with prior FWC/ONB/AT traceability.

### Modified Capabilities
No changes to existing canonical product specs here. At FWD-00 reconcile with current MQTT/persistence/qualification and FWC delta, keep only approved active change or integrate additions without duplicated requirement IDs. All original docs/evidence/versions preserved. Actual Firmware placement after audit and owner review, not tied to Enterprise 0.17.0.

## Impact

Full TZ and task in docs/firmware/enterprise-0.17.0, immutable Enterprise 0.17.0 and Firmware 0.16/FWAT packages, both blocker registers. Expected native C++/Tasmota/PlatformIO and existing persistence/MQTT lifecycle, QA/fixtures, exact paths after audit. Candidate dependencies FW 0.8 MQTT, FW 0.10 Persistence, FW 0.12 Qualification; do not skip current release. Stage FWD-00…06 gates, all documentation-planned: no runtime performed and HIL stays BLOCKED without separate approval.
