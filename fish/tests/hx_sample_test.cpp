#include "../../tasmota/tasmota_xsns_sensor/fish_hx_sample.h"
#include <cassert>
#include <cstdio>
int main() {
  for (uint32_t n=0; n<16777216u; ++n) {
    const int32_t expected = n < 8388608u ? int32_t(n) : -int32_t(16777216u-n);
    assert(FishHxDecode24(uint8_t(n>>16),uint8_t(n>>8),uint8_t(n)) == expected);
  }
  puts("PASS: all 16777216 signed ADC encodings");
}
