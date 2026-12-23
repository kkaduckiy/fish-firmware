#include "../../tasmota/tasmota_xsns_sensor/fish_hx_endurance.h"
#include <cassert>
#include <cstdio>
int main() {
 FishHxEndurance e; uint32_t n=0xffff0000u;
 assert(e.start(n,15000,true)); assert(!e.start(n,15000,true));
 for(uint32_t j=0;j<100;++j) {
  n+=5000; assert(e.tick(n,true,false,j,j+1,14900,true)==e.StartFault);
  assert(e.tick(n+3000,false,true,j+1,j+1,14800,true)==e.None);
  n+=20000; assert(e.tick(n,false,true,j+1,j+1,14800,true)==e.ClearFault);
  n+=3000; assert(e.tick(n,true,false,j+1,j+2,14700,true)==e.None);
  assert(e.completed==j+1);
 }
 assert(e.phase==e.Pass && e.minHeap==14700 && e.maxRecovery==3000);
 assert(e.start(n,15000,true)); assert(e.stop()==e.ClearFault && e.phase==e.Cancelled);
 assert(e.start(n,15000,true)); assert(e.tick(n,false,false,0,0,15000,false)==e.ClearFault && e.phase==e.Fail);
 assert(e.start(n,15000,true)); e.tick(n+5000,true,false,0,1,15000,true);
 assert(e.tick(n+8000,true,false,0,1,15000,true)==e.ClearFault && e.phase==e.Fail);
 std::printf("100 simulated cycles, wrap, cancellation, calibration and missing timeout PASS; state=%zu bytes\n",sizeof(e));
}
