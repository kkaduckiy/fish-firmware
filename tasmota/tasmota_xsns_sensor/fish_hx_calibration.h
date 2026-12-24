#pragma once
#include <stdint.h>
#include <limits.h>

namespace FishHxCalibration {
enum class Error : uint8_t { Ok, Precision, Reference, RawRange, Polarity, Factor, Tare, Offset, Arithmetic };
struct Candidate { uint32_t factor; int32_t tare; int32_t offset; };
// Inputs are filtered signed ADC counts multiplied by precision, not grams.
inline bool rawValid(int32_t raw, uint8_t precision) {
  return precision >= 1 && precision <= 20 &&
    int64_t(raw) >= -8388608LL * precision && int64_t(raw) <= 8388607LL * precision;
}
inline Error validate(uint32_t factor, int32_t tare, uint8_t precision,
                      uint32_t reference, uint16_t maxKg, int32_t &offset) {
  if (!precision || precision > 20) return Error::Precision;
  if (!reference || reference >= uint32_t(maxKg) * 1000u) return Error::Reference;
  if (!factor || factor > INT32_MAX) return Error::Factor;
  if (!tare) return Error::Tare; // Native zero sentinel means automatic tare.
  const int64_t product = int64_t(tare) * factor;
  if (product < INT32_MIN || product > INT32_MAX) return Error::Offset;
  if (!rawValid(int32_t(product), precision)) return Error::RawRange;
  // Native subtraction must remain representable across the ADC domain.
  if (-8388608LL * precision - product < INT32_MIN ||
      8388607LL * precision - product > INT32_MAX) return Error::Arithmetic;
  offset = int32_t(product);
  return Error::Ok;
}
inline Error calculate(int32_t zero, int32_t loaded, uint8_t precision,
                       uint32_t reference, uint16_t maxKg, Candidate &out) {
  if (!precision || precision > 20) return Error::Precision;
  if (!reference || reference >= uint32_t(maxKg) * 1000u) return Error::Reference;
  if (!rawValid(zero, precision) || !rawValid(loaded, precision)) return Error::RawRange;
  const int64_t delta = int64_t(loaded) - zero;
  if (delta <= 0) return Error::Polarity;
  const int64_t factor = delta / reference;
  if (!factor || factor > INT32_MAX) return Error::Factor;
  Candidate next = {uint32_t(factor), int32_t(int64_t(zero) / factor), 0};
  const Error error = validate(next.factor, next.tare, precision, reference, maxKg, next.offset);
  if (error == Error::Ok) out = next;
  return error;
}
} // namespace FishHxCalibration
