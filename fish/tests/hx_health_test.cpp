#include "../../tasmota/tasmota_xsns_sensor/fish_hx_health.h"
#include <cassert>
#include <cstdio>
int main() {
  using C=FishHxFaultClassifier; using V=FishHxValidation;
  FishHxHealth h;
  assert(h.get(V::Unavailable,true,false,true,false,false).state==C::Initializing);
  h.startupTimeout(); assert(h.get(V::Unavailable,true,false,true,false,false).flags & C::StartupTimeout);
  h.initialized(); assert(h.startupCount==1);
  assert(h.get(V::Ok,true,false,false,false,true).state==C::Ready);
  h.runtimeTimeout();
  for(int i=0;i<100;++i) assert(h.get(V::Unavailable,true,true,false,false,false).flags & C::RuntimeTimeout);
  h.initialized(); assert(h.get(V::Unavailable,true,false,false,false,false).flags & C::RuntimeTimeout);
  h.freshWindow(); assert(h.get(V::Ok,true,false,false,false,false).state==C::Recovering);
  assert(h.get(V::Stale,true,false,false,false,true).flags & C::Stale);
  assert(!h.get(V::Unavailable,true,false,false,false,true).valid);
  assert(h.get(V::Ok,true,false,false,true,true).state==C::Calibrating);
  assert(h.get(V::Ok,true,false,false,false,true).state==C::Ready);
  puts("HX health PASS");
}
