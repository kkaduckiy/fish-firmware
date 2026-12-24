#pragma once
#include <stdint.h>
class FishHxFault {
 public:
  void start(uint32_t now, bool managed = false) { since_ = now; active_ = true; managed_ = managed; }
  void clear() { active_ = false; }
  bool blocked(uint32_t now) const {
    return active_ && (managed_ || uint32_t(now - since_) < 20000u);
  }
  void tick(uint32_t now) { if (!blocked(now)) clear(); }
 private:
  uint32_t since_ = 0;
  bool active_ = false;
  bool managed_ = false;
};
static_assert(sizeof(FishHxFault) <= 8, "fault injection budget");
