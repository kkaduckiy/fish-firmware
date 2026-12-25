#include "../../tasmota/tasmota_xsns_sensor/fish_hx_fault_classifier.h"
#include <cassert>
#include <cstdio>
int main() {
  using C=FishHxFaultClassifier; using V=FishHxValidation;
  const uint16_t expected[]={0,C::Unavailable,C::Stale,C::Underload,C::Overload,C::RangeConfig};
  unsigned count=0;
  for(unsigned reason=0;reason<6;++reason) for(unsigned m=0;m<512;++m) {
    C::Input i={static_cast<V::Reason>(reason),bool(m&1),bool(m&2),bool(m&4),bool(m&8),bool(m&16),bool(m&32),bool(m&64),bool(m&128),bool(m&256)};
    uint16_t f=expected[reason];
    const uint16_t bits[]={C::StartupTimeout,C::RuntimeTimeout,C::NegativeRail,C::PositiveRail,C::CalibrationInvalid,C::Injected};
    for(unsigned b=0;b<6;++b) if(bool(m&(1u<<b))!=(b==4)) f|=bits[b];
    auto r=C::classify(i); assert(r.flags==f);
    assert(r.valid==(!f&&!i.initializing&&!i.calibrating));
    assert(r.stable==(r.valid&&i.stable));
    if(f & ~(C::Unavailable|C::CalibrationInvalid)) assert(r.state==C::Fault);
    else if(i.calibrating) assert(r.state==C::Calibrating);
    else if(i.initializing) assert(r.state==C::Initializing);
    else if(f) assert(r.state==C::Fault);
    else assert(r.state==(i.stable?C::Ready:C::Recovering));
    ++count;
  }
  std::printf("Fault classifier: %u combinations PASS; Result=%zu bytes\n",count,sizeof(C::Result));
}
