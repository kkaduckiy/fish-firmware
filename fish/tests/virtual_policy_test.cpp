#include "../../tasmota/tasmota_xdrv_driver/fish_virtual_policy.h"
#include <cassert>
#include <cstdio>
int main() {
  using P = FishVirtualExecution::Phase;
  FishVirtualPolicy p;
  assert(!p.start(0,false)); assert(p.start(0,true)); assert(!p.start(1,true));
  p.tick(2999,true); assert(p.execution().logicalOn());
  p.tick(3000,true); assert(p.execution().phase()==P::Completed);
  assert(p.start(4000,true)); p.stop(); assert(p.execution().phase()==P::Interrupted);
  assert(p.start(5000,true)); p.tick(5001,false); assert(!p.execution().logicalOn());
  assert(p.start(6000,true)); p.tick(5999,true); assert(p.execution().phase()==P::Fault); assert(!p.start(7000,true));
  FishVirtualPolicy q; assert(q.start(0xfffffff0u,true)); q.tick(2984,true); assert(q.execution().phase()==P::Completed);
  std::printf("Virtual policy PASS; state=%zu bytes\n",sizeof(p));
}
