#include "../../tasmota/tasmota_xdrv_driver/fish_stop_input.h"
#include <cassert>
#include <cstdio>
int main() {
  FishStopInput i;
  assert(i.blocked()); assert(!i.sample(0,false));
  i.sample(99,false); assert(i.blocked()); i.sample(100,false); assert(!i.blocked());
  assert(i.sample(101,true)); assert(i.blocked());
  i.sample(150,false); i.sample(200,true); i.sample(201,false);
  i.sample(300,false); assert(i.blocked()); i.sample(301,false); assert(!i.blocked());
  i.sample(0xffffff00u,true); i.sample(0xffffffd0u,false); i.sample(0x34u,false); assert(!i.blocked());
  puts("STOP input fixture PASS");
}
