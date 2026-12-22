#pragma once
#include <stdint.h>
struct FishDiagnosticState {
  uint32_t ticks = 0;
  uint32_t minHeap = 0;
  bool ready = false;
  void init(uint32_t heap) { ticks = 0; minHeap = heap; ready = true; }
  void tick(uint32_t heap) { if (!ready) return; if (ticks != UINT32_MAX) ++ticks; if (heap < minHeap) minHeap = heap; }
};
