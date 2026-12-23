#pragma once
#include <stdint.h>
class FishHxFault {
 public:
  void start(uint32_t now) { since_ = now; active_ = true; }
  void clear() { active_ = false; }
  bool blocked(uint32_t now) {
    if (active_ && uint32_t(now - since_) >= 20000u) { clear(); }
    return active_;
  }
 private:
  uint32_t since_ = 0;
  bool active_ = false;
};
static_assert(sizeof(FishHxFault) <= 8, "fault injection budget");
