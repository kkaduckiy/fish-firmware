#include "../../tasmota/tasmota_xdrv_driver/fish_embedded_core.h"
#include <cassert>
#include <cstdio>
int main() {
  FishEmbeddedCore c;
  c.tick(100, true); assert(c.phase()==FishEmbeddedCore::Phase::Boot && !c.online());
  c.boot(100, false); assert(c.latched() && !c.logicalOn() && c.phase()==FishEmbeddedCore::Phase::Blocked);
  c.tick(1100,true); assert(c.elapsed()==1000 && c.transitions()==1 && c.online());
  c.tick(2100,true); assert(c.transitions()==1);
  c.tick(3100,false); c.tick(4100,true); assert(c.transitions()==3 && c.latched() && !c.logicalOn());
  c.boot(0xfffffff0u,true); c.tick(0x10u,true); assert(c.elapsed()==32 && c.phase()==FishEmbeddedCore::Phase::Blocked);
  c.tick(0x0fu,true); assert(c.phase()==FishEmbeddedCore::Phase::ClockFault);
  c.tick(0x20u,false); assert(c.phase()==FishEmbeddedCore::Phase::ClockFault && !c.logicalOn());
  c.boot(0,false); assert(c.elapsed()==0 && c.transitions()==0 && c.latched());
  c.tick(0x7fffffffu,false); c.tick(0xfffffffeu,false); c.tick(10,false); assert(c.elapsed()==UINT32_MAX);
  std::printf("Embedded lifecycle: PASS; state=%zu bytes\n", sizeof(c));
}
