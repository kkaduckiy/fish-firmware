#pragma once
#include "fish_hx_snapshot.h"
// Diagnostic contract only. Range and stability are not qualified yet.
class FishHxValidation {
 public:
  enum Reason : uint8_t { Ok=0, Unavailable=1, Stale=2 };
  static Reason check(const FishWeightSnapshot& s) {
    if (s.ageMs == UINT32_MAX) return Unavailable;
    if (s.ageMs >= 2000u) return Stale;
    return s.available ? Ok : Unavailable;
  }
};
