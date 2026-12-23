#pragma once
#include <stdint.h>

// Input: ten signed 24-bit ADC samples. Sort in place, preserving legacy rounding.
inline long FishHxTrimmedMean10(long (&samples)[10]) {
  for (uint32_t i = 0; i < 10; ++i) {
    for (uint32_t j = i + 1; j < 10; ++j) {
      if (samples[j] > samples[i]) {
        const long tmp = samples[i];
        samples[i] = samples[j];
        samples[j] = tmp;
      }
    }
  }
  int32_t sum = 0; // Six signed 24-bit values fit in int32_t.
  for (uint32_t i = 2; i < 8; ++i) { sum += samples[i]; }
  return sum / 6;
}
