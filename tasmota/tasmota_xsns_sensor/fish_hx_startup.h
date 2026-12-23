#pragma once
#include <stdint.h>

// Called by the single XSNS34 owner. No allocation or waiting.
class FishHxStartup {
 public:
  bool begin(uint32_t now) {
    if (phase_ == Idle || (phase_ == Retry && uint32_t(now - since_) >= 5000)) {
      phase_ = Waiting; since_ = now; return true;
    }
    return false;
  }
  bool poll(uint32_t now, bool ready) {
    if (phase_ != Waiting) { return false; }
    if (ready) { return true; }
    if (uint32_t(now - since_) >= 1000) { finish(now, false); }
    return false;
  }
  void finish(uint32_t now, bool ok) {
    phase_ = ok ? Done : Retry; since_ = now;
    if (!ok) { retried_ = true; }
  }
  bool waiting() const { return phase_ == Waiting; }
  bool retried() const { return retried_; }
 private:
  enum Phase : uint8_t { Idle, Waiting, Retry, Done };
  uint32_t since_ = 0;
  Phase phase_ = Idle;
  bool retried_ = false;
};
static_assert(sizeof(FishHxStartup) <= 8, "HX startup state budget");
