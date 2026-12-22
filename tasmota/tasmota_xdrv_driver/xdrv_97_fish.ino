// Fish FW 0.3.0 diagnostic adapter. No actuator or command ingress.
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#define XDRV_97 97
#include "tasmota_xdrv_driver/fish_diagnostic_state.h"
#include "tasmota_xdrv_driver/fish_embedded_core.h"
#include "tasmota_xdrv_driver/fish_virtual_hal.h"
static FishVirtualExecution FishExecution;
static FishDiagnosticState FishDiag;
static FishEmbeddedCore FishCore;
const char kFishCommands[] PROGMEM = "Fish|Version|Status|Info|Diagnostics|Memory";
void CmndFishVersion(void) { Response_P(PSTR("{\"FishVersion\":\"0.3.0\"}")); }
void CmndFishStatus(void) {
  Response_P(PSTR("{\"FishStatus\":{\"Phase\":\"%s\",\"PhysicalActuation\":false,\"CoreIntegrated\":false,\"LifecycleIntegrated\":true,\"CorePhase\":\"%s\",\"Latched\":true,\"LogicalOn\":false,\"ExecutionIntegrated\":true,\"ExecutionPhase\":\"%s\",\"VirtualOn\":%s}}"), FishDiag.ready ? "DIAGNOSTIC" : "BOOT", FishCore.phaseName(), FishVirtualHal::phaseName(FishExecution), FishVirtualHal::output(FishExecution) ? "true" : "false");
}
void CmndFishInfo(void) { Response_P(PSTR("{\"FishInfo\":{\"Profile\":\"TTGO T12 Rev.A\",\"Channels\":1,\"Xdrv\":97}}")); }
void CmndFishDiagnostics(void) {
  Response_P(PSTR("{\"FishDiagnostics\":{\"Ticks\":%u,\"MinHeapBytes\":%u,\"SafetyQualified\":false,\"Online\":%s,\"NetworkTransitions\":%u,\"ElapsedMs\":%u}}"), FishDiag.ticks, FishDiag.minHeap, FishCore.online() ? "true" : "false", FishCore.transitions(), FishCore.elapsed());
}
void CmndFishMemory(void) { Response_P(PSTR("{\"FishMemory\":{\"HeapBytes\":%u,\"StateBytes\":%u}}"), (unsigned)ESP.getFreeHeap(), (unsigned)(sizeof(FishDiag) + sizeof(FishCore) + sizeof(FishExecution))); }
void (* const FishCommand[])(void) PROGMEM = { &CmndFishVersion, &CmndFishStatus, &CmndFishInfo, &CmndFishDiagnostics, &CmndFishMemory };
bool Xdrv97(uint32_t function) {
  switch (function) {
    case FUNC_INIT: FishExecution = FishVirtualExecution{}; FishDiag.init(ESP.getFreeHeap()); FishCore.boot(millis(), MqttIsConnected()); break;
    case FUNC_EVERY_SECOND: FishExecution.tick(millis()); FishDiag.tick(ESP.getFreeHeap()); FishCore.tick(millis(), MqttIsConnected()); break;
    case FUNC_COMMAND: return DecodeCommand(kFishCommands, FishCommand);
    case FUNC_ACTIVE: return true;
  }
  return false;
}
#endif
