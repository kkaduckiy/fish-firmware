#include "../../tasmota/tasmota_xsns_sensor/fish_hx_validation.h"
#include <cassert>
#include <cstdio>
int main() {
  using V=FishHxValidation;
  FishHxSnapshot p;
  assert(V::check(p.get(0,true,0,0))==V::Unavailable);
  p.publish(0xfffffff0u);
  assert(V::check(p.get(0,true,0,0))==V::Ok);
  assert(V::check(p.get(1983,true,350,0))==V::Ok);
  assert(V::check(p.get(1984,true,350,0))==V::Stale);
  assert(V::check(p.get(0,false,350,0))==V::Unavailable);
  p.invalidate(); assert(V::check(p.get(0,true,350,0))==V::Unavailable);
  p.publish(100); assert(V::check(p.get(101,true,350,0))==V::Ok);
  FishWeightSnapshot inconsistent={350,0,0,1,2000,true};
  assert(V::check(inconsistent)==V::Stale);
  puts("Validation PASS: 8 cases; no persistent state");
}
