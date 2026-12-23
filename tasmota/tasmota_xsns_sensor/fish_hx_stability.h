#pragma once
#include <stdint.h>
class FishHxStability {
 public:
  void reset() { count_ = 0; }
  void update(bool valid, uint32_t seq, int32_t grams) {
    if (!valid) { reset(); return; }
    if (count_ && seq == seq_) return;
    if (count_ && uint32_t(seq - seq_) != 1u) reset();
    seq_ = seq;
    if (count_ < 3) values_[count_++] = grams;
    else { values_[0] = values_[1]; values_[1] = values_[2]; values_[2] = grams; }
  }
  uint8_t count() const { return count_; }
  uint32_t span() const {
    if (!count_) return 0;
    int32_t lo = values_[0], hi = lo;
    for (uint8_t i = 1; i < count_; ++i) {
      if (values_[i] < lo) lo = values_[i];
      if (values_[i] > hi) hi = values_[i];
    }
    return uint32_t(int64_t(hi) - int64_t(lo));
  }
  bool stable() const { return count_ == 3 && span() <= 2; }
 private:
  int32_t values_[3] = {};
  uint32_t seq_ = 0;
  uint8_t count_ = 0;
};
static_assert(sizeof(FishHxStability) <= 20, "Stability state budget");
