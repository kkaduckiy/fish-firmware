#pragma once
#include <stdint.h>

// Decode signed 24-bit two's complement without implementation-defined casts.
inline int32_t FishHxDecode24(uint8_t high, uint8_t mid, uint8_t low) {
  const uint32_t bits = (uint32_t(high) << 16) | (uint32_t(mid) << 8) | low;
  return int32_t(bits) - ((bits & 0x800000u) ? 16777216 : 0);
}
