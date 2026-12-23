#include "../../tasmota/tasmota_xsns_sensor/fish_hx_runtime.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_startup.h"
#include <cassert>
#include <cstdio>
int main() {
  FishHxRuntime r; FishHxStartup s;
  assert(s.begin(0)); assert(s.poll(0,true)); s.finish(0,true);
  r.begin(0); assert(!r.fresh()); assert(!r.expired(1999));
  r.sample(1000); r.window(); assert(r.fresh());
  assert(!r.expired(2999)); assert(r.expired(3000));
  r.begin(3000); s.finish(3000,false); assert(!r.fresh());
  assert(!s.begin(7999)); assert(s.begin(8000)); assert(s.poll(8000,true));
  s.finish(8000,true); r.begin(8000); assert(!r.fresh());
  r.sample(9000); r.window(); assert(r.fresh());
  r.begin(0xffffff00u); assert(!r.expired(0x6cfu)); assert(r.expired(0x6d0u));
  std::printf("HX runtime policy: PASS; state=%zu bytes\n", sizeof(r));
}
