#include "../../tasmota/tasmota_xsns_sensor/fish_hx_snapshot.h"
#include <cassert>
#include <cstdio>
int main() {
  FishHxSnapshot s;
  assert(!s.get(0,true,0,0).available);
  s.publish(100);
  auto a=s.get(101,true,0,-84916);
  assert(a.available && a.weightGrams==0 && a.raw==-84916 && a.sequence==1 && a.ageMs==1);
  assert(s.get(102,true,0,0).sequence==1);
  assert(!s.get(102,false,349,55442).available);
  assert(s.get(2099,true,349,55442).available);
  assert(!s.get(2100,true,349,55442).available);
  s.invalidate(); assert(!s.get(103,true,349,55442).available);
  s.publish(0xfffffff0u); a=s.get(0x10,true,349,55442);
  assert(a.available && a.ageMs==32 && a.sequence==2);
  printf("Snapshot policy PASS; state=%zu bytes\n",sizeof(s));
}
