#include "../../tasmota/tasmota_xsns_sensor/fish_hx_startup.h"
#include <cassert>
#include <cstdio>
int main() {
  FishHxStartup a;
  assert(a.begin(2000)); assert(!a.begin(2100));
  assert(!a.poll(2999,false)); assert(!a.poll(3000,false));
  assert(a.retried()); assert(!a.begin(7999)); assert(a.begin(8000));
  assert(a.poll(8100,true)); a.finish(8100,false);
  assert(!a.begin(13099)); assert(a.begin(13100));
  assert(a.poll(13100,true)); a.finish(13100,true);
  assert(!a.begin(99999)); assert(!a.poll(99999,true));
  FishHxStartup b; assert(b.begin(0xffffff00u));
  assert(!b.poll(0x2e7u,false)); assert(!b.retried());
  assert(!b.poll(0x2e8u,false)); assert(b.retried());
  FishHxStartup c; assert(c.begin(0)); assert(c.poll(0,true));
  c.finish(0,true); assert(!c.retried());
  std::printf("HX startup: PASS; state=%zu bytes\n", sizeof(a));
}
