#pragma once
#include "fish_hx_calibration.h"

// Pure session controller. Caller owns sampling, interlocks and persistence.
class FishHxCalibrationSession {
 public:
  enum class Phase : uint8_t { Idle, WaitZero, WaitReference, Ready, Completed, Failed, Cancelled };
  enum class Failure : uint8_t { None, Timeout, SensorLost, InvalidRaw, Calculation, Unsafe };
  struct Sample { int32_t raw; uint32_t sequence; bool available; bool stable; };
  bool active() const { return phase_ == Phase::WaitZero || phase_ == Phase::WaitReference || phase_ == Phase::Ready; }
  Phase phase() const { return phase_; }
  Failure failure() const { return failure_; }
  FishHxCalibration::Error error() const { return error_; }
  bool start(uint32_t now, uint8_t precision, uint32_t reference, uint16_t maxKg, const Sample &s, bool safe) {
    if (active() || !safe || !s.available || !precision || precision > 20 || !reference || reference >= uint32_t(maxKg)*1000u) return false;
    precision_ = precision; reference_ = reference; maxKg_ = maxKg;
    failure_ = Failure::None; error_ = FishHxCalibration::Error::Ok;
    candidate_ = {}; zero_ = 0; sequence_ = s.sequence;
    since_ = now; phase_ = Phase::WaitZero; return true;
  }
  void tick(uint32_t now, bool available, bool safe) {
    if (!active()) return;
    if (!safe) fail(Failure::Unsafe);
    else if (!available) fail(Failure::SensorLost);
    else if (uint32_t(now - since_) >= 60000u) fail(Failure::Timeout);
  }
  bool capture(uint32_t now, const Sample &s, bool safe) {
    tick(now, s.available, safe);
    if (phase_ != Phase::WaitZero && phase_ != Phase::WaitReference) return false;
    if (!s.stable || s.sequence == sequence_) return false;
    if (!FishHxCalibration::rawValid(s.raw, precision_)) { fail(Failure::InvalidRaw); return false; }
    sequence_ = s.sequence;
    if (phase_ == Phase::WaitZero) { zero_ = s.raw; phase_ = Phase::WaitReference; }
    else {
      error_ = FishHxCalibration::calculate(zero_, s.raw, precision_, reference_, maxKg_, candidate_);
      if (error_ != FishHxCalibration::Error::Ok) { fail(Failure::Calculation); return false; }
      phase_ = Phase::Ready;
    }
    since_ = now; return true;
  }
  bool candidate(FishHxCalibration::Candidate &out) const {
    if (phase_ != Phase::Ready) return false;
    out = candidate_; return true;
  }
  bool commitCandidate(uint8_t precision, uint16_t maxKg, uint32_t &reference,
                       FishHxCalibration::Candidate &out) const {
    if (phase_ != Phase::Ready || precision != precision_ || maxKg != maxKg_) return false;
    int32_t offset = 0;
    if (FishHxCalibration::validate(candidate_.factor, candidate_.tare, precision_, reference_, maxKg_, offset)
        != FishHxCalibration::Error::Ok || offset != candidate_.offset) return false;
    reference = reference_; out = candidate_; return true;
  }
  // Acknowledgement only: caller must perform a successful synchronous commit
  // after tick and candidate retrieval, without yielding or changing interlocks.
  bool acknowledgeCommit(uint32_t now, bool available, bool safe) {
    tick(now, available, safe);
    if (phase_ != Phase::Ready) return false;
    phase_ = Phase::Completed; candidate_ = {}; return true;
  }
  bool cancel() {
    if (!active()) return false;
    phase_ = Phase::Cancelled; candidate_ = {}; return true;
  }
 private:
  void fail(Failure f) { failure_ = f; phase_ = Phase::Failed; candidate_ = {}; }
  FishHxCalibration::Candidate candidate_{};
  uint32_t since_ = 0, sequence_ = 0, reference_ = 0;
  int32_t zero_ = 0;
  uint16_t maxKg_ = 0;
  uint8_t precision_ = 0;
  Phase phase_ = Phase::Idle;
  Failure failure_ = Failure::None;
  FishHxCalibration::Error error_ = FishHxCalibration::Error::Ok;
};
static_assert(sizeof(FishHxCalibrationSession) <= 40, "Calibration session RAM budget");
