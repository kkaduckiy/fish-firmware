#pragma once
#include <stdint.h>
// Isolated virtual duration fixture. Never connected to GPIO or MQTT ingress.
class FishVirtualExecution {
 public:
  enum class Phase : uint8_t { Idle, Running, Completed, Interrupted, Fault };
  bool start(uint32_t now, uint32_t duration, uint32_t hardLimit) {
    if (phase_ != Phase::Idle || !duration || !hardLimit || duration > hardLimit || hardLimit > 0x7fffffffu) return false;
    last_ = now; remaining_ = duration; phase_ = Phase::Running; return true;
  }
  void tick(uint32_t now) {
    if (phase_ != Phase::Running) return;
    uint32_t delta = now - last_; last_ = now;
    if (delta >= 0x80000000u) { remaining_ = 0; phase_ = Phase::Fault; }
    else if (delta >= remaining_) { remaining_ = 0; phase_ = Phase::Completed; }
    else remaining_ -= delta;
  }
  void stop() { if (phase_ == Phase::Running) { remaining_ = 0; phase_ = Phase::Interrupted; } }
  bool logicalOn() const { return phase_ == Phase::Running; }
  uint32_t remaining() const { return remaining_; }
  Phase phase() const { return phase_; }
 private:
  uint32_t last_ = 0, remaining_ = 0;
  Phase phase_ = Phase::Idle;
};
static_assert(sizeof(FishVirtualExecution) <= 16, "virtual fixture RAM budget");
