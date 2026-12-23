#pragma once
#include <stdint.h>

class FishHxRuntime {
 public:
  void begin(uint32_t now) { last_ = now; fresh_ = false; }
  void sample(uint32_t now) { last_ = now; }
  bool expired(uint32_t now) const { return uint32_t(now - last_) >= 2000u; }
  void window() { fresh_ = true; }
  bool fresh() const { return fresh_; }
 private:
  uint32_t last_ = 0;
  bool fresh_ = false;
};
static_assert(sizeof(FishHxRuntime) <= 8, "HX runtime state budget");
