#pragma once
#include <stdint.h>
// Assert on first sampled press; release requires 100 ms stable high.
class FishStopInput {
 public:
  bool sample(uint32_t now, bool pressed) {
    if (pressed) { blocked_ = true; releasing_ = false; return true; }
    if (blocked_) {
      if (!releasing_) { since_ = now; releasing_ = true; }
      else if (uint32_t(now - since_) >= 100u) { blocked_ = false; releasing_ = false; }
    }
    return false;
  }
  bool blocked() const { return blocked_; }
 private:
  uint32_t since_ = 0;
  bool blocked_ = true;
  bool releasing_ = false;
};
