#pragma once
#include <stdint.h>

// Diagnostic release: channel 1 is permanently inhibited. No arm API.
struct FishSafetyGate {
  static constexpr uint32_t mask(uint32_t requested) {
    return requested & ~uint32_t(1);
  }
  static constexpr bool permits(uint32_t device) { return device != 1; }
};
