#include <cassert>
#include <cstdio>
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_endurance.h"
int main() {
  using E=FishHxEndurance;
  E e; uint32_t n=UINT32_MAX-1000, t=0,i=1;
  assert(!e.start(n,14000,false,true)); assert(e.start(n,14000,true,true));
  assert(!e.start(n,14000,true));
  for(int c=0;c<100;++c){
    n+=5000; assert(e.tick(n,true,false,t,i,14000,true)==E::StartFault);
    ++t; n+=3000; assert(e.tick(n,false,true,t,i,13900,true,true)==E::None);
    n+=17000; assert(e.tick(n,false,true,t,i,13900,true,true)==E::ClearFault);
    ++i; n+=12000; assert(e.tick(n,true,false,t,i,13800,true)==E::None);
  }
  assert(e.phase==E::Pass && e.completed==100 && e.maxRecovery==12000 && e.minHeap==13800);
  assert(e.start(n,14000,true,true)); assert(e.stop()==E::ClearFault && e.phase==E::Cancelled);
  assert(e.start(n,14000,true,true)); n+=5000; e.tick(n,true,false,t,i,14000,true); n+=3000; ++t;
  assert(e.tick(n,false,true,t,i,14000,true,false)==E::ClearFault && e.error==3);
  assert(e.start(n,14000,true)); n+=5000; e.tick(n,true,false,t,i,14000,true); ++t; n+=20000; e.tick(n,false,true,t,i,14000,true); ++i; n+=11000;
  assert(e.tick(n,true,false,t,i,14000,true)==E::ClearFault && e.error==4);
  assert(e.start(n,14000,true,true)); assert(e.tick(n,true,false,t,i,14000,false)==E::ClearFault && e.error==1);
  std::printf("Regression PASS: 100 simulated cycles, wrap, rejection, cancellation, invalid window, legacy deadline, calibration; state=%zu bytes\n",sizeof(e));
}
