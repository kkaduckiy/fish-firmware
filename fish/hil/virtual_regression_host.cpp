#include <cassert>
#include <iostream>
#include "fish_regression.h"
#include "fish_stop_latch.h"
int main() {
  FishVirtualPolicy p; FishRegression r; FishStopLatch stop;
  assert(stop.latched());
  assert(!r.start(0, 12000, p, !stop.latched()));
  assert(stop.reset(true, true)); // isolated host object, never device STOP
  assert(r.start(0, 12000, p, true));
  assert(!r.start(0, 12000, p, true));
  assert(!p.start(0, true));
  for (uint32_t t=1000; t<=400000 && r.active(); t+=1000) {
    p.tick(t, true); r.tick(t, 11000, p, true);
  }
  assert(r.completed()==100 && !r.active());
  assert(std::string(r.name())=="PASS" && !p.execution().logicalOn());
  assert(r.maxDuration()==3000 && r.minHeap()==11000);
  std::cout << "PASS 100 virtual operations; concurrent start rejected\n";
  assert(r.start(500000, 12000, p, true));
  r.cancel(p, 501000);
  assert(std::string(r.name())=="CANCELLED" && !p.execution().logicalOn());
  r.tick(510000, 12000, p, true);
  assert(r.completed()==0 && !r.active());
  std::cout << "PASS cancellation; no automatic continuation\n";
  assert(r.start(520000, 12000, p, true));
  stop.stop(); p.tick(521000, false); r.tick(521000, 12000, p, false);
  assert(std::string(r.name())=="FAIL" && !p.execution().logicalOn());
  std::cout << "PASS unhealthy transition\n";
}
