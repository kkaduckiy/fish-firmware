#pragma once
#include "fish_virtual_hal.h"
// Fixed diagnostic fixture only. No external operation parameters or actuator.
class FishVirtualPolicy {
 public:
  bool start(uint32_t now, bool healthy) {
    if (!healthy || execution_.logicalOn() || execution_.phase() == FishVirtualExecution::Phase::Fault) return false;
    execution_ = FishVirtualExecution{};
    return execution_.start(now, 3000, 5000);
  }
  void tick(uint32_t now, bool healthy) {
    if (!healthy) execution_.stop();
    else execution_.tick(now);
  }
  void stop() { execution_.stop(); }
  const FishVirtualExecution& execution() const { return execution_; }
 private:
  FishVirtualExecution execution_;
};
