#include "../../tasmota/tasmota_xsns_sensor/fish_hx_fault.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_runtime.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_startup.h"
#include <cassert>
#include <cstdio>
int main() {
  FishHxFault f; FishHxRuntime r; FishHxStartup s;
  assert(!f.blocked(0));
  for (uint32_t i=0;i<100;++i) {
    uint32_t t=0xffff0000u+i*30000u;
    f.start(t); r.begin(t); r.window();
    assert(f.blocked(t+1999)); assert(!r.expired(t+1999));
    assert(r.expired(t+2000)); r.begin(t+2000); s.finish(t+2000,false);
    assert(!r.fresh()); assert(!s.begin(t+6999)); assert(s.begin(t+7000));
    assert(!s.poll(t+7000,!f.blocked(t+7000))); assert(!s.poll(t+8000,false));
    assert(f.blocked(t+19999)); assert(!f.blocked(t+20000));
    assert(s.begin(t+20000)); assert(s.poll(t+20000,true)); s.finish(t+20000,true);
    r.begin(t+20000); assert(!r.fresh()); r.sample(t+21000); r.window(); assert(r.fresh());
  }
  f.start(0); f.clear(); assert(!f.blocked(1));
  std::printf("100 simulated policy cycles PASS; injection state=%zu bytes\n",sizeof(f));
}
