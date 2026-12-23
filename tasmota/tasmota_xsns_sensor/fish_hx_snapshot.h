#pragma once
#include <stdint.h>
struct FishWeightSnapshot {
  int32_t weightGrams, raw;
  uint32_t timestampMs, sequence, ageMs;
  bool available;
};
class FishHxSnapshot {
 public:
  void invalidate() { ready_ = false; }
  void publish(uint32_t now) { timestamp_ = now; ++sequence_; ready_ = true; }
  FishWeightSnapshot get(uint32_t now, bool eligible, int32_t weight, int32_t raw) const {
    const uint32_t age = now - timestamp_;
    const bool available = ready_ && eligible && age < 2000u;
    return {available ? weight : 0, available ? raw : 0, timestamp_, sequence_, ready_ ? age : UINT32_MAX, available};
  }
 private:
  uint32_t timestamp_ = 0, sequence_ = 0;
  bool ready_ = false;
};
static_assert(sizeof(FishHxSnapshot) <= 12, "Snapshot state budget");
