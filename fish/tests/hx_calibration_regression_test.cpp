#include "../../tasmota/tasmota_xsns_sensor/fish_hx_calibration_session.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
using S = FishHxCalibrationSession;
using C = FishHxCalibration::Candidate;
static void advance(S &s, unsigned phase, uint32_t t) {
  assert(s.start(t,1,350,20,{-84000,1,true,true},true));
  if (phase >= 2) assert(s.capture(t+1,{-84000,2,true,true},true));
  if (phase >= 3) assert(s.capture(t+2,{56000,3,true,true},true));
}
int main() {
  unsigned cases=0;
  for (unsigned phase=1;phase<=3;++phase) {
    for (unsigned fault=0;fault<4;++fault) {
      for (uint32_t t : {uint32_t(100), uint32_t(UINT32_MAX-10)}) {
        S s; advance(s,phase,t); C c{7,8,9}; uint32_t ref=99;
        if (fault==0) assert(s.cancel());
        if (fault==1) s.tick(t+phase-1+60000u,true,true);
        if (fault==2) s.tick(t+phase,false,true);
        if (fault==3) s.tick(t+phase,true,false);
        assert(!s.active()); assert(!s.candidate(c));
        assert(!s.commitCandidate(1,20,ref,c));
        assert(!s.acknowledgeCommit(t+phase,true,true));
        assert(ref==99 && c.factor==7 && c.tare==8 && c.offset==9);
        assert(s.start(t+phase+60001u,1,350,20,{-84000,4,true,true},true));
        ++cases;
      }
    }
  }
  for (unsigned i=0;i<1000;++i) {
    S s; uint32_t t=UINT32_MAX-i; C c{}; uint32_t ref=0;
    assert(!s.commitCandidate(1,20,ref,c));
    advance(s,1,t); assert(!s.commitCandidate(1,20,ref,c));
    assert(s.capture(t+1,{-84000,2,true,true},true));
    assert(!s.commitCandidate(1,20,ref,c));
    assert(s.capture(t+2,{56000,3,true,true},true));
    assert(!s.commitCandidate(2,20,ref,c));
    assert(!s.commitCandidate(1,21,ref,c));
    assert(s.commitCandidate(1,20,ref,c));
    assert(ref==350 && c.factor==400 && c.tare==-210 && c.offset==-84000);
    assert(s.acknowledgeCommit(t+3,true,true));
    assert(!s.acknowledgeCommit(t+4,true,true));
    assert(!s.commitCandidate(1,20,ref,c));
    S reboot; assert(reboot.phase()==S::Phase::Idle && !reboot.candidate(c));
    ++cases;
  }
  printf("PASS: %u session scenarios (24 fault/cancel, 1000 commit/restart-object); no flash or driver exercised\n",cases);
}
