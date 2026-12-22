#include "../../tasmota/tasmota_xdrv_driver/fish_safety_gate.h"
#include <cassert>
#include <cstdio>
int main() {
  for (uint32_t i = 0; i < 65536; ++i) {
    assert((FishSafetyGate::mask(i) & 1u) == 0);
    assert((FishSafetyGate::mask(i) & ~1u) == (i & ~1u));
    assert(FishSafetyGate::mask(FishSafetyGate::mask(i)) == FishSafetyGate::mask(i));
  }
  assert(FishSafetyGate::mask(UINT32_MAX) == UINT32_MAX-1);
  assert(!FishSafetyGate::permits(1));
  assert(FishSafetyGate::permits(2));
  std::puts("Safety gate: PASS (65536 masks, idempotence, channel isolation)");
}
