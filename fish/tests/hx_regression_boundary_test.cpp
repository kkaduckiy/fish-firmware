#include <cassert>
#include <cstdio>
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_fault.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_endurance.h"
int main() {
  using E=FishHxEndurance;
  for (uint32_t delay=0; delay<=250; ++delay) {
    E e; FishHxFault f; uint32_t n=UINT32_MAX-10000;
    assert(e.start(n,14000,true,true));
    n+=5000; assert(e.tick(n,true,false,0,1,14000,true)==E::StartFault);
    f.start(n,true);
    assert(e.tick(n+3000,false,true,1,1,14000,true,true)==E::None);
    for(uint32_t d=19999;d<=20001+delay;++d) { assert(f.blocked(n+d)); f.tick(n+d); assert(f.blocked(n+d)); }
    n+=20000+delay;
    assert(e.tick(n,false,true,1,1,14000,true,true)==E::ClearFault);
    f.clear(); assert(!f.blocked(n));
    assert(e.tick(n+3356,true,false,1,2,14000,true)==E::None);
    assert(e.completed==1 && e.phase==E::Pause);
  }
  FishHxFault f; f.start(0); assert(f.blocked(19999)); assert(!f.blocked(20000)); f.tick(20000); assert(!f.blocked(0));
  f.start(0,true); assert(f.blocked(20001)); f.clear(); assert(!f.blocked(20001));
  std::puts("Boundary PASS: 251 delays, wrap, repeated reads, manual expiry");
}
