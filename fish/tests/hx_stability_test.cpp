#include "../../tasmota/tasmota_xsns_sensor/fish_hx_stability.h"
#include <cassert>
#include <cstdio>
int main() {
  FishHxStability s;
  assert(!s.stable());
  s.update(true, 1, 350); s.update(true, 1, 350); assert(s.count()==1);
  s.update(true, 2, 349); assert(!s.stable());
  s.update(true, 3, 351); assert(s.stable() && s.span()==2);
  s.update(true, 4, 348); assert(!s.stable() && s.span()==3);
  s.update(true, 5, 0); s.update(true, 6, 0); s.update(true, 7, 0); assert(s.stable());
  s.update(false, 7, 0); assert(!s.stable() && s.count()==0);
  s.update(true, 8, 0); s.update(true, 10, 0); assert(s.count()==1);
  s.reset(); s.update(true, UINT32_MAX, 0); s.update(true, 0, 0); s.update(true, 1, 0); assert(s.stable());
  s.reset(); s.update(true, 1, INT32_MIN); s.update(true, 2, INT32_MAX); assert(s.span()==UINT32_MAX);
  s.reset(); s.update(true, 1, -2); s.update(true, 2, 0); s.update(true, 3, 1); assert(!s.stable());
  std::printf("Stability PASS; state=%zu bytes\n", sizeof(s));
}
