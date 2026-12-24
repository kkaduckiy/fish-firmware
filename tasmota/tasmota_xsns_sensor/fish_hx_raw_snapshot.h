#pragma once
#include "fish_hx_calibration_session.h"
// Independent filtered ADC stream; no dependency on calibrated grams.
class FishHxRawSnapshot {
 public:
  void invalidate() { count_ = 0; }
  void publish(uint32_t now, int32_t raw, uint8_t precision) {
    ++sequence_;
    if (!FishHxCalibration::rawValid(raw, precision)) { invalidate(); return; }
    if (precision != precision_ || uint32_t(now - time_) >= 2000u) invalidate();
    precision_ = precision; time_ = now;
    values_[0] = values_[1]; values_[1] = values_[2]; values_[2] = raw;
    if (count_ < 3) ++count_;
  }
  FishHxCalibrationSession::Sample get(uint32_t now, bool eligible) const {
    const bool available = eligible && count_ && uint32_t(now - time_) < 2000u;
    int32_t lo = values_[0], hi = lo;
    for (unsigned i=1; i<3; ++i) { if (values_[i]<lo) lo=values_[i]; if (values_[i]>hi) hi=values_[i]; }
    return {available ? values_[2] : 0, sequence_, available,
      available && count_ == 3 && int64_t(hi)-lo <= 800};
  }
 private:
  int32_t values_[3]{};
  uint32_t sequence_=0, time_=0;
  uint8_t count_=0, precision_=0;
};
static_assert(sizeof(FishHxRawSnapshot)<=24, "Raw snapshot RAM budget");
