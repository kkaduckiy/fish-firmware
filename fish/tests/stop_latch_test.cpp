#include "../../tasmota/tasmota_xdrv_driver/fish_stop_latch.h"
#include "../../tasmota/tasmota_xdrv_driver/fish_regression.h"
#include <cassert>
#include <cstdio>
int main() {
  FishStopLatch latch; FishVirtualPolicy p; FishRegression r;
  assert(latch.latched()); assert(!p.start(0,!latch.latched()));
  assert(!latch.reset(false,true)); assert(!latch.reset(true,false));
  assert(latch.reset(true,true)); assert(r.start(0,16000,p,!latch.latched()));
  latch.stop(); r.cancel(p,10); p.stop();
  assert(latch.latched() && !p.execution().logicalOn() && !r.active());
  assert(!r.start(11,16000,p,!latch.latched()));
  latch.stop(); assert(latch.reset(true,true)); assert(!p.execution().logicalOn());
  assert(p.start(12,!latch.latched()));
  latch = FishStopLatch{}; p = FishVirtualPolicy{};
  assert(latch.latched() && !p.execution().logicalOn());
  puts("STOP latch diagnostic fixture PASS");
}
