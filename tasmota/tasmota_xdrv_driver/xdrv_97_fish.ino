// Fish FW 0.3.0 diagnostic adapter. No actuator or command ingress.
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#define XDRV_97 97
#include "tasmota_xdrv_driver/fish_diagnostic_state.h"
#include "tasmota_xdrv_driver/fish_embedded_core.h"
#include "tasmota_xdrv_driver/fish_virtual_policy.h"
#include "tasmota_xdrv_driver/fish_regression.h"
#include "tasmota_xdrv_driver/fish_stop_latch.h"
#include "tasmota_xdrv_driver/fish_stop_input.h"
static FishStopLatch FishStop;
static FishStopInput FishInput;
static FishVirtualPolicy FishPolicy;
static FishRegression FishRun;
static FishDiagnosticState FishDiag;
static FishEmbeddedCore FishCore;
// Profile-specific input; Tasmota owns pin configuration and pull-up.
static bool FishStopMapped() { return PinUsed(GPIO_KEY1, 2) && Pin(GPIO_KEY1, 2) == 13; }
static void FishApplyStop() {
  FishStop.stop();
  FishRun.cancel(FishPolicy, millis());
  FishPolicy.stop();
}
static void FishPollStop() {
  if (FishInput.sample(millis(), !FishStopMapped() || digitalRead(13) == LOW)) FishApplyStop();
}
const char kFishCommands[] PROGMEM = "Fish|Version|Status|Info|Diagnostics|Memory|TestStart|TestStop|RegressionStart|RegressionStatus|RegressionStop|EmergencyStop|FaultReset|SafetyStatus";
void CmndFishVersion(void) { Response_P(PSTR("{\"FishVersion\":\"0.3.0\"}")); }
void CmndFishStatus(void) {
  Response_P(PSTR("{\"FishStatus\":{\"Phase\":\"%s\",\"PhysicalActuation\":false,\"CoreIntegrated\":false,\"LifecycleIntegrated\":true,\"CorePhase\":\"%s\",\"Latched\":true,\"LogicalOn\":false,\"ExecutionIntegrated\":true,\"ExecutionPhase\":\"%s\",\"VirtualOn\":%s}}"), FishDiag.ready ? "DIAGNOSTIC" : "BOOT", FishCore.phaseName(), FishVirtualHal::phaseName(FishPolicy.execution()), FishVirtualHal::output(FishPolicy.execution()) ? "true" : "false");
}
void CmndFishInfo(void) { Response_P(PSTR("{\"FishInfo\":{\"Profile\":\"TTGO T12 Rev.A\",\"Channels\":1,\"Xdrv\":97}}")); }
void CmndFishDiagnostics(void) {
  Response_P(PSTR("{\"FishDiagnostics\":{\"Ticks\":%u,\"MinHeapBytes\":%u,\"SafetyQualified\":false,\"Online\":%s,\"NetworkTransitions\":%u,\"ElapsedMs\":%u}}"), FishDiag.ticks, FishDiag.minHeap, FishCore.online() ? "true" : "false", FishCore.transitions(), FishCore.elapsed());
}
void CmndFishMemory(void) { Response_P(PSTR("{\"FishMemory\":{\"HeapBytes\":%u,\"StateBytes\":%u}}"), (unsigned)ESP.getFreeHeap(), (unsigned)(sizeof(FishDiag) + sizeof(FishCore) + sizeof(FishPolicy) + sizeof(FishRun) + sizeof(FishStop) + sizeof(FishInput))); }
void CmndFishTestStart(void) {
  FishPollStop();
  const bool accepted = FishDiag.ready && !FishInput.blocked() && !FishStop.latched() && !FishRun.active() && FishPolicy.start(millis(), FishCore.phase() == FishEmbeddedCore::Phase::Blocked);
  Response_P(PSTR("{\"FishTestStart\":%s}"), accepted ? "true" : "false");
}
void CmndFishTestStop(void) {
  FishRun.cancel(FishPolicy, millis());
  FishPolicy.stop();
  Response_P(PSTR("{\"FishTestStop\":true}"));
}
void CmndFishRegressionStart(void) {
  FishPollStop();
  const bool accepted = FishDiag.ready && !FishInput.blocked() && !FishStop.latched() && FishRun.start(millis(), ESP.getFreeHeap(), FishPolicy, FishCore.phase() == FishEmbeddedCore::Phase::Blocked);
  Response_P(PSTR("{\"FishRegressionStart\":%s}"), accepted ? "true" : "false");
}
void CmndFishRegressionStatus(void) {
  Response_P(PSTR("{\"FishRegressionStatus\":{\"Phase\":\"%s\",\"Completed\":%u,\"Target\":100,\"MinHeapBytes\":%u,\"MaxDurationMs\":%u,\"ElapsedMs\":%u}}"), FishRun.name(), (unsigned)FishRun.completed(), (unsigned)FishRun.minHeap(), (unsigned)FishRun.maxDuration(), (unsigned)FishRun.elapsed(millis()));
}
void CmndFishRegressionStop(void) {
  FishRun.cancel(FishPolicy, millis());
  Response_P(PSTR("{\"FishRegressionStop\":true}"));
}
void CmndFishEmergencyStop(void) {
  FishApplyStop();
  Response_P(PSTR("{\"FishEmergencyStop\":true}"));
}
void CmndFishFaultReset(void) {
  FishPollStop();
  const bool accepted = FishStop.reset(!FishInput.blocked() && FishDiag.ready && FishCore.phase() == FishEmbeddedCore::Phase::Blocked && FishPolicy.execution().phase() != FishVirtualExecution::Phase::Fault, !FishRun.active() && !FishPolicy.execution().logicalOn());
  Response_P(PSTR("{\"FishFaultReset\":%s}"), accepted ? "true" : "false");
}
void CmndFishSafetyStatus(void) {
  Response_P(PSTR("{\"FishSafetyStatus\":{\"StopLatched\":%s,\"PhysicalActuation\":false,\"HardwareStopIntegrated\":false,\"LocalStopMapped\":%s,\"LocalStopBlocked\":%s}}"), FishStop.latched() ? "true" : "false", FishStopMapped() ? "true" : "false", FishInput.blocked() ? "true" : "false");
}
void (* const FishCommand[])(void) PROGMEM = { &CmndFishVersion, &CmndFishStatus, &CmndFishInfo, &CmndFishDiagnostics, &CmndFishMemory, &CmndFishTestStart, &CmndFishTestStop, &CmndFishRegressionStart, &CmndFishRegressionStatus, &CmndFishRegressionStop, &CmndFishEmergencyStop, &CmndFishFaultReset, &CmndFishSafetyStatus };
bool Xdrv97(uint32_t function) {
  switch (function) {
    case FUNC_INIT: FishInput = FishStopInput{}; FishStop = FishStopLatch{}; FishRun = FishRegression{}; FishPolicy = FishVirtualPolicy{}; FishDiag.init(ESP.getFreeHeap()); FishCore.boot(millis(), MqttIsConnected()); break;
    case FUNC_EVERY_50_MSECOND: FishPollStop(); break;
    case FUNC_EVERY_SECOND: FishPollStop(); FishDiag.tick(ESP.getFreeHeap()); FishCore.tick(millis(), MqttIsConnected()); FishPolicy.tick(millis(), !FishInput.blocked() && !FishStop.latched() && FishCore.phase() == FishEmbeddedCore::Phase::Blocked); FishRun.tick(millis(), ESP.getFreeHeap(), FishPolicy, !FishInput.blocked() && !FishStop.latched() && FishCore.phase() == FishEmbeddedCore::Phase::Blocked); break;
    case FUNC_COMMAND: return DecodeCommand(kFishCommands, FishCommand);
    case FUNC_ACTIVE: return true;
  }
  return false;
}
#endif
