#pragma once
#include "fish_virtual_execution.h"
// Read-only virtual output projection; no GPIO, relay or network API.
class FishVirtualHal {
 public:
  static bool output(const FishVirtualExecution& execution) { return execution.logicalOn(); }
  static const char* phaseName(const FishVirtualExecution& execution) {
    switch (execution.phase()) {
      case FishVirtualExecution::Phase::Idle: return "IDLE";
      case FishVirtualExecution::Phase::Running: return "RUNNING";
      case FishVirtualExecution::Phase::Completed: return "COMPLETED";
      case FishVirtualExecution::Phase::Interrupted: return "INTERRUPTED";
      case FishVirtualExecution::Phase::Fault: return "FAULT";
    }
    return "FAULT";
  }
};
