#pragma once
#include "fish_hx_validation.h"

// Pure diagnostic contract. Inputs are evidence, not inferred physical causes.
class FishHxFaultClassifier {
 public:
  enum Flag : uint16_t {
    Unavailable=1u<<0, Stale=1u<<1, StartupTimeout=1u<<2,
    RuntimeTimeout=1u<<3, NegativeRail=1u<<4, PositiveRail=1u<<5,
    Underload=1u<<6, Overload=1u<<7, RangeConfig=1u<<8,
    CalibrationInvalid=1u<<9, Injected=1u<<10
  };
  struct Input {
    FishHxValidation::Reason validation;
    bool startupTimeout, runtimeTimeout, negativeRail, positiveRail;
    bool calibrated, injected, initializing, calibrating, stable;
  };
  enum State : uint8_t { Initializing=0, Ready=1, Fault=2, Recovering=3, Calibrating=4 };
  struct Result { uint16_t flags; State state; bool valid; bool stable; };
  static Result classify(const Input& i) {
    uint16_t f=0;
    switch(i.validation) {
      case FishHxValidation::Ok: break;
      case FishHxValidation::Stale: f|=Stale; break;
      case FishHxValidation::Underload: f|=Underload; break;
      case FishHxValidation::Overload: f|=Overload; break;
      case FishHxValidation::RangeConfig: f|=RangeConfig; break;
      default: f|=Unavailable; break;
    }
    if(i.startupTimeout) f|=StartupTimeout;
    if(i.runtimeTimeout) f|=RuntimeTimeout;
    if(i.negativeRail) f|=NegativeRail;
    if(i.positiveRail) f|=PositiveRail;
    if(!i.calibrated) f|=CalibrationInvalid;
    if(i.injected) f|=Injected;
    const uint16_t hard=f & ~(Unavailable|CalibrationInvalid);
    const bool valid=!f && !i.initializing && !i.calibrating;
    const State state=hard ? Fault : i.calibrating ? Calibrating :
      i.initializing ? Initializing : f ? Fault : i.stable ? Ready : Recovering;
    return {f,state,valid,valid && i.stable};
  }
};
static_assert(sizeof(FishHxFaultClassifier::Result)<=6,"diagnostic result budget");
