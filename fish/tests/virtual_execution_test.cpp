#include "../../tasmota/tasmota_xdrv_driver/fish_virtual_hal.h"
#include <cassert>
#include <cstdio>
int main() {
  using P = FishVirtualExecution::Phase;
  FishVirtualExecution a;
  assert(!FishVirtualHal::output(a)); assert(FishVirtualHal::phaseName(a)[0]=='I');
  assert(!a.start(0,0,100)); assert(!a.start(0,101,100)); assert(!a.start(0,1,0x80000000u));
  assert(a.start(0xfffffff0u,32,100)); assert(!a.start(0,1,100));
  assert(FishVirtualHal::output(a)); a.tick(0); assert(a.logicalOn() && a.remaining()==16); a.tick(16); assert(a.phase()==P::Completed && !a.logicalOn());
  assert(!FishVirtualHal::output(a)); assert(!a.start(20,1,100));
  FishVirtualExecution b; assert(b.start(100,50,100)); b.stop(); b.tick(200); assert(b.phase()==P::Interrupted && !b.logicalOn());
  FishVirtualExecution c; assert(c.start(100,50,100)); c.tick(99); assert(c.phase()==P::Fault && !c.logicalOn());
  std::printf("Virtual duration fixture PASS; state=%zu bytes\n", sizeof(a));
}
