#include "../../tasmota/tasmota_xsns_sensor/fish_hx_filter.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_health.h"
#include "../../tasmota/tasmota_xsns_sensor/fish_hx_sample.h"
#include <cassert>
#include <cstdio>

int main() {
  using Fault = FishHxFaultClassifier;
  using Validation = FishHxValidation;
  FishHxHealth health;
  FishWeightSnapshot snapshot = {0, 0, 0, 1, 100, true};
  const auto status = [&](int32_t grams, uint32_t maxGrams) {
    return health.get(Validation::range(snapshot, grams, maxGrams),
                      true, false, false, false, true);
  };
  constexpr uint32_t maxWeight = 20000;

  health.observeRaw(FishHxDecode24(0x80, 0x00, 0x01));
  health.observeRaw(FishHxDecode24(0x7f, 0xff, 0xfe));
  assert(status(-2, maxWeight).flags == 0);
  assert(status(maxWeight, maxWeight).flags == 0);
  assert(status(-3, maxWeight).flags == Fault::Underload);
  assert(status(maxWeight + 1, maxWeight).flags == Fault::Overload);
  assert(status(0, 0).flags == Fault::RangeConfig);
  health.discardWindow();

  const long negativeRail = FishHxDecode24(0x80, 0, 0);
  const long positiveRail = FishHxDecode24(0x7f, 0xff, 0xff);
  long window[10] = {negativeRail, 100, 100, 100, 100, 100, 100, positiveRail, 100, 100};
  health.observeRaw(window[0]);
  const auto negative = status(100, maxWeight);
  assert(negative.flags == Fault::NegativeRail);
  assert(negative.state == Fault::Fault && !negative.valid && !negative.stable);

  for (int i = 1; i < 10; ++i) {
    health.observeRaw(window[i]);
  }
  assert(FishHxTrimmedMean10(window) == 100);
  health.freshWindow();
  const auto bothRails = Fault::NegativeRail | Fault::PositiveRail;
  assert(status(100, maxWeight).flags == bothRails);
  assert(status(maxWeight + 1, maxWeight).flags == (bothRails | Fault::Overload));
  assert(status(-3, maxWeight).flags == (bothRails | Fault::Underload));
  assert(status(0, 0).flags == (bothRails | Fault::RangeConfig));

  health.observeRaw(100);
  assert(status(100, maxWeight).flags == bothRails);
  health.observeRaw(positiveRail);
  health.runtimeTimeout();  // Drop the partial window but keep the active evidence.
  snapshot.ageMs = UINT32_MAX;
  assert(status(maxWeight + 1, maxWeight).flags == (bothRails | Fault::RuntimeTimeout | Fault::Unavailable));
  health.initialized();
  snapshot.ageMs = 100;
  for (int i = 0; i < 10; ++i) {
    health.observeRaw(100);
  }
  health.freshWindow();
  assert(status(100, maxWeight).state == Fault::Ready);
  assert(status(100, maxWeight).flags == 0);

  health.observeRaw(positiveRail);
  assert(status(100, maxWeight).flags == Fault::PositiveRail);
  health.discardWindow();  // Settings changes may also abandon part of a window.
  assert(status(100, maxWeight).flags == Fault::PositiveRail);
  puts("HX saturation PASS");
}
