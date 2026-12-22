#include "../../tasmota/tasmota_xdrv_driver/fish_diagnostic_state.h"
#include <cassert>
int main() { FishDiagnosticState s; s.tick(1); assert(!s.ready && s.ticks==0); s.init(16000); s.tick(15000); s.tick(17000); assert(s.ticks==2 && s.minHeap==15000); s.ticks=UINT32_MAX; s.tick(14000); assert(s.ticks==UINT32_MAX && s.minHeap==14000); s.init(16000); assert(s.ticks==0 && s.minHeap==16000); }
