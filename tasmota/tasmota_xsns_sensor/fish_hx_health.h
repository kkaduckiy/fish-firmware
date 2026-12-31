#pragma once
#include "fish_hx_fault_classifier.h"
class FishHxHealth {
 public:
  void startupTimeout() { ++startupCount; startupFailed = true; }
  void runtimeTimeout() {
    runtimeFailed = true;
    discardWindow();
  }
  void initialized() { startupFailed = false; }
  void observeRaw(int32_t sample) {
    constexpr int32_t minAdc = -8388608;
    constexpr int32_t maxAdc = 8388607;
    if (sample == minAdc) { windowRails |= FishHxFaultClassifier::NegativeRail; }
    if (sample == maxAdc) { windowRails |= FishHxFaultClassifier::PositiveRail; }
    activeRails |= windowRails;
  }
  void discardWindow() { windowRails = 0; }
  void freshWindow() {
    runtimeFailed = false;
    // Keep every observed rail active until a complete clean window.
    if (!windowRails) { activeRails = 0; }
    discardWindow();
  }
  FishHxFaultClassifier::Result get(FishHxValidation::Reason reason, bool calibrated,
      bool injected, bool initializing, bool calibrating, bool stable) const {
    return FishHxFaultClassifier::classify({reason, startupFailed, runtimeFailed,
      (activeRails & FishHxFaultClassifier::NegativeRail) != 0,
      (activeRails & FishHxFaultClassifier::PositiveRail) != 0,
      calibrated, injected, initializing, calibrating, stable});
  }
  uint32_t startupCount = 0;
 private:
  bool startupFailed = false, runtimeFailed = false;
  uint8_t windowRails = 0, activeRails = 0;
};
static_assert(sizeof(FishHxHealth)<=8,"health state budget");
