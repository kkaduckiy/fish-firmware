#pragma once
#include "fish_hx_fault_classifier.h"
class FishHxHealth {
 public:
  void startupTimeout() { ++startupCount; startupFailed = true; }
  void runtimeTimeout() { runtimeFailed = true; }
  void initialized() { startupFailed = false; }
  void freshWindow() { runtimeFailed = false; }
  FishHxFaultClassifier::Result get(FishHxValidation::Reason reason, bool calibrated,
      bool injected, bool initializing, bool calibrating, bool stable) const {
    return FishHxFaultClassifier::classify({reason, startupFailed, runtimeFailed,
      false, false, calibrated, injected, initializing, calibrating, stable});
  }
  uint32_t startupCount = 0;
 private:
  bool startupFailed = false, runtimeFailed = false;
};
static_assert(sizeof(FishHxHealth)<=8,"health state budget");
