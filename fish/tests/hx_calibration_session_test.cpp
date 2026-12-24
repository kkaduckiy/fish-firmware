#include "../../tasmota/tasmota_xsns_sensor/fish_hx_calibration_session.h"
#include <cassert>
#include <cstdio>
using S = FishHxCalibrationSession;
int main() {
  S s; S::Sample z{-84400, 1, true, true}, l{55600, 3, true, true};
  FishHxCalibration::Candidate c{7,8,9};
  assert(!s.start(0,1,350,20,z,false));
  assert(s.start(0,1,350,20,z,true));
  assert(!s.start(0,1,350,20,z,true));
  assert(!s.capture(1,z,true));
  z.sequence=2; z.stable=false; assert(!s.capture(2,z,true));
  z.stable=true; assert(s.capture(3,z,true));
  assert(!s.capture(4,z,true)); assert(!s.candidate(c));
  assert(s.capture(5,l,true)); assert(s.candidate(c));
  assert(c.factor==400 && c.tare==-211 && c.offset==-84400);
  uint32_t ref=0;
  assert(!s.commitCandidate(2,20,ref,c)); assert(ref==0);
  assert(!s.commitCandidate(1,21,ref,c)); assert(ref==0);
  assert(s.commitCandidate(1,20,ref,c)); assert(ref==350);
  assert(s.acknowledgeCommit(6,true,true));
  assert(!s.commitCandidate(1,20,ref,c)); assert(!s.candidate(c));
  assert(s.phase()==S::Phase::Completed);
  for (unsigned i=0;i<3;++i) {
    assert(s.start(10,1,350,20,z,true));
    if(i>0){++z.sequence;assert(s.capture(11,z,true));}
    if(i>1){l.sequence=z.sequence+1;assert(s.capture(12,l,true));}
    assert(s.cancel()); assert(!s.candidate(c)); assert(!s.cancel());
  }
  assert(s.start(UINT32_MAX-100,1,350,20,z,true));
  s.tick(uint32_t(UINT32_MAX-100u+59999u),true,true); assert(s.active());
  s.tick(uint32_t(UINT32_MAX-100u+60000u),true,true); assert(s.failure()==S::Failure::Timeout);
  assert(s.start(0,1,350,20,z,true)); s.tick(1,false,true); assert(s.failure()==S::Failure::SensorLost);
  assert(s.start(0,1,350,20,z,true)); s.tick(1,true,false); assert(s.failure()==S::Failure::Unsafe);
  assert(s.start(0,1,350,20,z,true)); ++z.sequence; assert(s.capture(1,z,true));
  l.sequence=z.sequence+1; l.raw=z.raw; assert(!s.capture(2,l,true)); assert(s.failure()==S::Failure::Calculation);
  assert(!s.candidate(c)); assert(c.factor==400);
  assert(s.start(0,1,350,20,z,true)); ++z.sequence; z.raw=INT32_MAX; assert(!s.capture(1,z,true)); assert(s.failure()==S::Failure::InvalidRaw);
  printf("PASS: session transitions, rejection, cancellation, wrap timeout, loss, interlock; state bytes=%zu\n",sizeof(S));
}
