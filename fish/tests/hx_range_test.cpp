#include "../../tasmota/tasmota_xsns_sensor/fish_hx_validation.h"
#include <cassert>
#include <cstdio>
int main() {
  using V=FishHxValidation;
  FishWeightSnapshot s={0,0,0,1,100,true};
  assert(V::range(s,-3,20000)==V::Underload);
  assert(V::range(s,-2,20000)==V::Ok);
  assert(V::range(s,0,20000)==V::Ok);
  assert(V::range(s,20000,20000)==V::Ok);
  assert(V::range(s,20001,20000)==V::Overload);
  assert(V::range(s,0,0)==V::RangeConfig);
  assert(V::range(s,0,UINT32_MAX)==V::RangeConfig);
  s.available=false; assert(V::range(s,-3,20000)==V::Unavailable);
  s.ageMs=2000; assert(V::range(s,20001,20000)==V::Stale);
  puts("Range PASS: 9 cases");
}
