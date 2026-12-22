#pragma once
#include "fish_virtual_policy.h"
// Diagnostic runner only; owns no physical output and never blocks.
class FishRegression {
 public:
  enum class Phase : uint8_t { Idle, Running, Passed, Failed, Cancelled };
  bool start(uint32_t now, uint32_t heap, FishVirtualPolicy& p, bool healthy) {
    if (active() || !healthy || !p.start(now, healthy)) return false;
    phase_=Phase::Running; completed_=0; minHeap_=heap; start_=now; mark_=now; waiting_=false; maxDuration_=0; return true;
  }
  void tick(uint32_t now, uint32_t heap, FishVirtualPolicy& p, bool healthy) {
    if (!active()) return;
    if (heap < minHeap_) minHeap_=heap;
    if (!healthy || now-mark_ >= 0x80000000u) { fail(p, now); return; }
    if (waiting_) {
      if (now-mark_ >= 1000) { if (!p.start(now, healthy)) { fail(p, now); return; } waiting_=false; mark_=now; }
      return;
    }
    const uint32_t elapsed=now-mark_;
    if (p.execution().phase()==FishVirtualExecution::Phase::Completed) {
      if (elapsed < 3000 || elapsed > 5000) { fail(p, now); return; }
      if (elapsed > maxDuration_) maxDuration_=elapsed;
      ++completed_; mark_=now; waiting_=true;
      if (completed_==100) { phase_=Phase::Passed; }
    } else if (!p.execution().logicalOn() || elapsed > 5000) fail(p, now);
  }
  void cancel(FishVirtualPolicy& p, uint32_t now) { if (active()) { p.stop(); mark_=now; phase_=Phase::Cancelled; } }
  bool active() const { return phase_==Phase::Running; }
  const char* name() const { switch(phase_) { case Phase::Idle:return "IDLE"; case Phase::Running:return "RUNNING"; case Phase::Passed:return "PASS"; case Phase::Failed:return "FAIL"; case Phase::Cancelled:return "CANCELLED"; } return "FAIL"; }
  uint32_t completed() const { return completed_; }
  uint32_t minHeap() const { return minHeap_; }
  uint32_t maxDuration() const { return maxDuration_; }
  uint32_t elapsed(uint32_t now) const { return phase_==Phase::Idle ? 0 : (active()?now:mark_)-start_; }
 private:
  void fail(FishVirtualPolicy& p, uint32_t now) { p.stop(); mark_=now; phase_=Phase::Failed; }
  uint32_t start_=0, mark_=0, minHeap_=0, maxDuration_=0, completed_=0;
  Phase phase_=Phase::Idle; bool waiting_=false;
};
