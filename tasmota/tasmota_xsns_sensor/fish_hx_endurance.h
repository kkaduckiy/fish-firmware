#pragma once
#include <stdint.h>
class FishHxEndurance {
 public:
  enum Phase : uint8_t { Idle, Pause, Inject, Recover, Pass, Fail, Cancelled };
  enum Action : uint8_t { None, StartFault, ClearFault };
  Phase phase = Idle;
  uint16_t completed = 0;
  uint32_t since = 0, minHeap = 0, maxRecovery = 0, timeouts = 0, inits = 0;
  bool validation = false;
  uint8_t error = 0;
  bool active() const { return phase == Pause || phase == Inject || phase == Recover; }
  bool start(uint32_t now, uint32_t heap, bool ready, bool validate = false) {
    if (active() || !ready) return false;
    validation = validate; error = 0; completed = 0; minHeap = heap; maxRecovery = 0; since = now; phase = Pause; return true;
  }
  Action stop() { if (active()) { phase = Cancelled; return ClearFault; } return None; }
  Action tick(uint32_t now, bool ready, bool offline, uint32_t t, uint32_t i, uint32_t heap, bool calibrationOk, bool invalidOk = true) {
    if (!active()) return None;
    if (heap < minHeap) minHeap = heap;
    if (!calibrationOk) { error = 1; phase = Fail; return ClearFault; }
    uint32_t elapsed = now - since;
    if (phase == Pause && elapsed >= 5000u) {
      if (!ready) { error = 2; phase = Fail; return ClearFault; }
      timeouts = t; inits = i; since = now; phase = Inject; return StartFault;
    }
    if (phase == Inject) {
      if (elapsed >= 3000u && (!offline || t - timeouts != 1u || (validation && !invalidOk))) { error = 3; phase = Fail; return ClearFault; }
      if (elapsed >= 20000u) { since = now; phase = Recover; return ClearFault; }
    }
    if (phase == Recover) {
      if (elapsed > (validation ? 15000u : 10000u) || t - timeouts != 1u || i - inits > 1u) { error = 4; phase = Fail; return ClearFault; }
      if (ready && i - inits == 1u) {
        if (elapsed > maxRecovery) maxRecovery = elapsed;
        ++completed; since = now; phase = completed == 100 ? Pass : Pause;
      }
    }
    return None;
  }
};
static_assert(sizeof(FishHxEndurance) <= 28, "endurance state budget");
