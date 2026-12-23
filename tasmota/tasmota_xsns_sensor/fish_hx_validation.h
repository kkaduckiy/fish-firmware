#pragma once
#include "fish_hx_snapshot.h"
// Diagnostic contract only. Range and stability are not qualified yet.
class FishHxValidation {
 public:
  enum Reason : uint8_t { Ok=0, Unavailable=1, Stale=2, Underload=3, Overload=4, RangeConfig=5 };
  static Reason check(const FishWeightSnapshot& s) {
    if (s.ageMs == UINT32_MAX) return Unavailable;
    if (s.ageMs >= 2000u) return Stale;
    return s.available ? Ok : Unavailable;
  }
  static Reason range(const FishWeightSnapshot& s, int32_t signedGrams, uint32_t maxGrams) {
    const Reason base = check(s);
    if (base != Ok) return base;
    if (!maxGrams || maxGrams > INT32_MAX) return RangeConfig;
    if (signedGrams < -2) return Underload;
    if (signedGrams > 0 && uint32_t(signedGrams) > maxGrams) return Overload;
    return Ok;
  }
};
