#include "../../tasmota/tasmota_xsns_sensor/fish_hx_calibration.h"
#include <cassert>
#include <cstdio>
using namespace FishHxCalibration;
int main() {
  Candidate c = {7, 8, 9};
  assert(calculate(-84400, 55600, 1, 350, 20, c) == Error::Ok);
  assert(c.factor == 400 && c.tare == -211 && c.offset == -84400);
  assert(calculate(-84400, -84400, 1, 350, 20, c) == Error::Polarity);
  assert(calculate(-84400, -84500, 1, 350, 20, c) == Error::Polarity);
  assert(calculate(-84400, -84399, 1, 350, 20, c) == Error::Factor);
  assert(calculate(0, 140000, 1, 350, 20, c) == Error::Tare);
  assert(calculate(-84400, 55600, 0, 350, 20, c) == Error::Precision);
  assert(calculate(-84400, 55600, 21, 350, 20, c) == Error::Precision);
  assert(calculate(-84400, 55600, 1, 0, 20, c) == Error::Reference);
  assert(calculate(-84400, 55600, 1, 20000, 20, c) == Error::Reference);
  assert(calculate(-84400, 55600, 1, 350, 0, c) == Error::Reference);
  assert(calculate(INT32_MIN, INT32_MAX, 20, 350, 20, c) == Error::RawRange);
  assert(c.factor == 400 && c.tare == -211 && c.offset == -84400);
  int32_t offset = 123;
  assert(validate(0, -211, 1, 50, 20, offset) == Error::Factor);
  assert(validate(UINT32_MAX, -211, 1, 50, 20, offset) == Error::Factor);
  assert(validate(INT32_MAX, -211, 1, 50, 20, offset) == Error::Offset);
  assert(validate(400, 0, 1, 50, 20, offset) == Error::Tare);
  assert(offset == 123);
  assert(validate(400, -211, 1, 50, 20, offset) == Error::Ok && offset == -84400);
  assert(rawValid(-8388608 * 20, 20));
  assert(rawValid(8388607 * 20, 20));
  assert(!rawValid(8388607 * 20 + 1, 20));
  puts("PASS: calibration arithmetic, native bounds, unchanged outputs on rejection");
}
