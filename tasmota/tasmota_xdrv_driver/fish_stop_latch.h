#pragma once
// Diagnostic only. Boot starts latched; reset never arms physical output.
class FishStopLatch {
 public:
  void stop() { latched_ = true; }
  bool reset(bool healthy, bool idle) {
    if (!healthy || !idle) return false;
    latched_ = false; return true;
  }
  bool latched() const { return latched_; }
 private:
  bool latched_ = true;
};
