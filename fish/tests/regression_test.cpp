#include "../../tasmota/tasmota_xdrv_driver/fish_regression.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main() {
  FishVirtualPolicy p; FishRegression r;
  assert(!r.start(0,16000,p,false)); assert(r.start(0,16000,p,true)); assert(!r.start(0,16000,p,true));
  for(uint32_t t=1000;t<=399000;t+=1000) { p.tick(t,true); r.tick(t,15000,p,true); }
  assert(!r.active() && r.completed()==100 && !p.execution().logicalOn());
  assert(!std::strcmp(r.name(),"PASS") && r.maxDuration()==3000 && r.minHeap()==15000 && r.elapsed(500000)==399000);
  assert(r.start(500000,16000,p,true)); r.cancel(p,500001); assert(!p.execution().logicalOn() && !std::strcmp(r.name(),"CANCELLED"));
  assert(r.start(600000,16000,p,true)); p.tick(606000,true); r.tick(606000,16000,p,true); assert(!std::strcmp(r.name(),"FAIL"));
  assert(r.start(700000,16000,p,true)); r.tick(701000,16000,p,false); assert(!p.execution().logicalOn() && !std::strcmp(r.name(),"FAIL"));
  assert(r.start(0xfffffff0u,16000,p,true)); p.tick(2984,true); r.tick(2984,16000,p,true); assert(r.completed()==1); r.cancel(p,2985);
  std::printf("Regression runner PASS; state=%zu bytes\n",sizeof(r));
}
