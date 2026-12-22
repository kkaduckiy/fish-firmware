#pragma once
#include <stdint.h>

// Diagnostic lifecycle subset of the host Supervisor, not its execution engine.
// No ingress, actuator, persistence, or authorization interface exists here.
class FishEmbeddedCore {
 public:
  enum class Phase : uint8_t { Boot, Blocked, ClockFault };
  void boot(uint32_t now, bool online) {
    phase_ = Phase::Blocked; last_ = now; online_ = online;
    elapsed_ = 0; transitions_ = 0;
  }
  void tick(uint32_t now, bool online) {
    if (phase_ == Phase::Boot) return;
    const uint32_t delta = now - last_;
    last_ = now;
    if (delta >= 0x80000000u) phase_ = Phase::ClockFault;
    else if (UINT32_MAX - elapsed_ < delta) elapsed_ = UINT32_MAX;
    else elapsed_ += delta;
    if (online != online_) {
      online_ = online;
      if (transitions_ != UINT32_MAX) ++transitions_;
    }
  }
  Phase phase() const { return phase_; }
  const char* phaseName() const {
    return phase_ == Phase::Boot ? "BOOT_SAFE" : phase_ == Phase::ClockFault ? "CLOCK_FAULT" : "BLOCKED";
  }
  bool online() const { return online_; }
  uint32_t elapsed() const { return elapsed_; }
  uint32_t transitions() const { return transitions_; }
  bool latched() const { return true; }
  bool logicalOn() const { return false; }
 private:
  uint32_t last_ = 0, elapsed_ = 0, transitions_ = 0;
  Phase phase_ = Phase::Boot;
  bool online_ = false;
};
static_assert(sizeof(FishEmbeddedCore) <= 24, "Fish core RAM budget");
