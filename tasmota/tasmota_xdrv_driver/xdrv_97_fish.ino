// Fish FW 0.3.0 diagnostic adapter. No actuator or command ingress.
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#define XDRV_97 97
#include "tasmota_xdrv_driver/fish_diagnostic_state.h"
static FishDiagnosticState FishDiag;
const char kFishCommands[] PROGMEM = "Fish|Version|Status|Info|Diagnostics|Memory";
void CmndFishVersion(void) { Response_P(PSTR("{\"FishVersion\":\"0.3.0\"}")); }
void CmndFishStatus(void) {
  Response_P(PSTR("{\"FishStatus\":{\"Phase\":\"%s\",\"PhysicalActuation\":false,\"CoreIntegrated\":false}}"), FishDiag.ready ? "DIAGNOSTIC" : "BOOT");
}
void CmndFishInfo(void) { Response_P(PSTR("{\"FishInfo\":{\"Profile\":\"TTGO T12 Rev.A\",\"Channels\":1,\"Xdrv\":97}}")); }
void CmndFishDiagnostics(void) {
  Response_P(PSTR("{\"FishDiagnostics\":{\"Ticks\":%u,\"MinHeapBytes\":%u,\"SafetyQualified\":false}}"), FishDiag.ticks, FishDiag.minHeap);
}
void CmndFishMemory(void) { Response_P(PSTR("{\"FishMemory\":{\"HeapBytes\":%u,\"StateBytes\":%u}}"), (unsigned)ESP.getFreeHeap(), (unsigned)sizeof(FishDiag)); }
void (* const FishCommand[])(void) PROGMEM = { &CmndFishVersion, &CmndFishStatus, &CmndFishInfo, &CmndFishDiagnostics, &CmndFishMemory };
bool Xdrv97(uint32_t function) {
  switch (function) {
    case FUNC_INIT: FishDiag.init(ESP.getFreeHeap()); break;
    case FUNC_EVERY_SECOND: FishDiag.tick(ESP.getFreeHeap()); break;
    case FUNC_COMMAND: return DecodeCommand(kFishCommands, FishCommand);
    case FUNC_ACTIVE: return true;
  }
  return false;
}
#endif
