# Fish HIL v0.1.0 — Stage 01
Python 3.10+, standard library runtime. Run from fish/hil: `python runner.py smoke`; with motor physically disconnected and 350 g reference load: `python runner.py regression --confirm-disconnected`. Copy .env.example to .env beside runner.py and set FISH_DEVICE_PASSWORD. Values are literal, without quotes; no interactive prompt. Never commit .env. HTTP only on isolated LAN; no proxy. Do not share raw reports outside trusted environment (network identifiers). No relay writes. Do not run concurrent operators/runners. On transport failure inspect device; cancellation is best effort. JSONL and result JSON archived automatically. pytest optional for host tests. Allure, CSV, MQTT and wrong-password negative test deferred. Hardware acceptance pending. Version 0.4.0 accepted provisionally based on observed API; not proof of fix installation.

```mermaid
flowchart LR
  Runner -->|Authenticated HTTP| Tasmota --> HX711
  Runner --> JSONL --> ZIP
```
```mermaid
stateDiagram-v2
  [*] --> Smoke
  Smoke --> Regression: explicit confirmation
  Regression --> Pass: 100 cycles
  Regression --> Fail: error or timeout
  Fail --> Cancel: best effort
```
```mermaid
sequenceDiagram
  Runner->>Tasmota: Sensor34 103
  loop every 5 seconds
    Runner->>Tasmota: Sensor34 104 / safety / diagnostics
    Tasmota-->>Runner: JSON
  end
```
