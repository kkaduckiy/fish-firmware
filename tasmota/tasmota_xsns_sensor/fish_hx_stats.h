#pragma once
#include <stdint.h>
#include "fish_hx_snapshot.h"
class FishHxStats {
 public:
  uint32_t count=0, unavailable=0, minHeap=0, maxAge=0, maxInterval=0, minInterval=0, intervalCount=0;
  uint32_t started=0, lastTime=0, lastSeq=0, duration=0;
  int32_t minimum=0, maximum=0, first=0, last=0;
  double mean=0, m2=0;
  // 0 idle, 1 running, 2 complete, 3 cancelled
  uint8_t phase=0;
  bool start(uint32_t now, uint32_t ms, uint32_t heap) {
    if (phase==1 || ms<1000 || ms>1800000) return false;
    *this=FishHxStats(); started=now; duration=ms; minHeap=heap; phase=1; return true;
  }
  void stop() { if (phase==1) phase=3; }
  void tick(uint32_t now, const FishWeightSnapshot& s, uint32_t heap) {
    if (phase!=1) return;
    if (now-started>=duration) { phase=2; return; }
    if (heap<minHeap) minHeap=heap;
    if (!s.available) { ++unavailable; return; }
    if (s.ageMs>maxAge) maxAge=s.ageMs;
    if (count && s.sequence==lastSeq) return;
    if (!count) { minimum=maximum=first=s.weightGrams; }
    else { uint32_t dt=s.timestampMs-lastTime; if (!intervalCount || dt<minInterval) minInterval=dt; if(dt>maxInterval) maxInterval=dt; ++intervalCount; }
    lastTime=s.timestampMs; lastSeq=s.sequence; last=s.weightGrams;
    if(last<minimum) minimum=last;
    if(last>maximum) maximum=last;
    ++count; double delta=double(last)-mean; mean+=delta/count; m2+=delta*(double(last)-mean);
  }
};
static_assert(sizeof(FishHxStats)<=96,"Statistics state budget");
