/*
  xsns_34_hx711.ino - HX711 load cell support for Tasmota

  Copyright (C) 2021  Theo Arends

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifdef USE_HX711
/*********************************************************************************************\
 * HX711 - Load cell as used in a scale
 *
 * Source: Sparkfun and https://github.com/bogde/HX711
 *
 * To reset the scale:
 * - Execute command Sensor34 1
 *
 * To calibrate the scale perform the following tasks:
 * - (Optional) Set reference weight once using command Sensor34 3 <reference weight in gram>
 * - Remove any weight from the scale
 * - Execute command Sensor34 2 <reference weight in gram> and follow messages shown
 * -------------------------------------------------------------------------------------------
 * I2C M5Unit (Mini)Scales(HX711 STM32) supported
 * 
 * I2C Address: 0x26
\*********************************************************************************************/

#define XSNS_34              34
#define XI2C_89              89      // See I2CDEVICES.md

#ifndef HX_MAX_WEIGHT
#define HX_MAX_WEIGHT        20000   // Default max weight in gram
#endif
#ifndef HX_REFERENCE
#define HX_REFERENCE         250     // Default reference weight for calibration in gram
#endif
#ifndef HX_SCALE
#define HX_SCALE             120     // Default result of measured weight / reference weight when scale is 1
#endif
#ifndef HX711_CAL_PRECISION
#define HX711_CAL_PRECISION  1       // When calibration is to course, raise this value to max 20 (otherwise uint32_t overflow)
#endif

#define HX_TIMEOUT           120     // A reading at default 10Hz (pin RATE to Gnd on HX711) can take up to 100 milliseconds
#define HX_SAMPLES           10      // Number of samples for average calculation
#define HX_CAL_TIMEOUT       15      // Calibration step window in number of seconds

#define HX_GAIN_128          1       // Channel A, gain factor 128
#define HX_GAIN_32           2       // Channel B, gain factor 32
#define HX_GAIN_64           3       // Channel A, gain factor 64

#define D_JSON_WEIGHT_RAW    "WeightRaw"
#define D_JSON_WEIGHT_RAW_ABS "AbsRaw"
#define D_JSON_WEIGHT_REF    "Ref"
#define D_JSON_WEIGHT_CAL    "Cal"
#define D_JSON_WEIGHT_PREC   "Prec"
#define D_JSON_WEIGHT_MAX    "Max"
#define D_JSON_WEIGHT_ITEM   "Item"
#define D_JSON_WEIGHT_CHANGE "Change"
#define D_JSON_WEIGHT_DELTA  "Delta"
#define D_JSON_WEIGHT_TARE   "Tare"
#define D_JSON_WEIGHT_ABSC_A "AbsConvA"
#define D_JSON_WEIGHT_ABSC_B "AbsConvB"

enum HxCalibrationSteps { HX_CAL_END, HX_CAL_LIMBO, HX_CAL_FINISH, HX_CAL_FAIL, HX_CAL_DONE, HX_CAL_FIRST, HX_CAL_RESET, HX_CAL_START };
enum HxCalibrationMsgs  { HX_MSG_CAL_FAIL, HX_MSG_CAL_DONE, HX_MSG_CAL_REFERENCE, HX_MSG_CAL_REMOVE };
const char kHxCalibrationStates[] PROGMEM = D_HX_CAL_FAIL "|" D_HX_CAL_DONE "|" D_HX_CAL_REFERENCE "|" D_HX_CAL_REMOVE;

typedef struct Hx_t {
  long reads[HX_SAMPLES];
  long raw_empty;
  long raw_absolute;
  long raw;
  long weight;
  long last_weight;
  long offset;
  long scale;
  long weight_diff;
  uint16_t weight_delta;
  uint8_t sample_count;
  uint8_t calibrate_step;
  uint8_t calibrate_timer;
  uint8_t calibrate_msg;
  int8_t pin_sck;
  int8_t pin_dout;
  bool tare_flg;
  bool weight_changed;
} Hx_t;
Hx_t* Hx = nullptr;

/*********************************************************************************************/

#if defined(USE_I2C) && defined(USE_HX711_M5SCALES)
// M5Unit scales (STM32) need at least 800mS delay before ready after power on
//  hence HxInit() is called 2 seconds after power on using FUNC_EVERY_SECOND

#ifndef HX_SCALES_ADDR
#define HX_SCALES_ADDR       0x26                    // M5Unit (Mini)Scales(HX711 STM32) default I2C address
#endif
#ifndef HX_SCALES_RAW_ADC
#define HX_SCALES_RAW_ADC    0x00                    // M5Unit MiniScales raw ADC register (U177)
//#define HX_SCALES_RAW_ADC    0x10                    // M5Unit Scales raw ADC register (U108)
#endif
#define HX_SCALES_I2C_ADDR   0xFF                    // M5Unit (Mini)Scales get I2C address register

bool HxM5Found(void) {
  uint8_t data = 0;
  if (!I2cReadBuffer(HX_SCALES_ADDR, HX_SCALES_I2C_ADDR, &data, 1, Hx->pin_dout)) {
    return (HX_SCALES_ADDR == data);                 // Verify I2C address with stored register
  }
  return false;
}

long HxM5ReadRaw(void) {
  long rawADC = -1;
  uint8_t data[4] = { 0 };
  if (!I2cReadBuffer(HX_SCALES_ADDR, HX_SCALES_RAW_ADC, data, 4, Hx->pin_dout)) {
#if (HX_SCALES_RAW_ADC == 0x00)                      // M5Unit MiniScales (U177)
    long rawADC1 = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
#else                                                // M5Unit Scales (U108)
    long rawADC1 = data[0];
    rawADC1 = (rawADC1 << 8) | data[1];
    rawADC1 = (rawADC1 << 8) | data[2];
    rawADC1 = (rawADC1 << 8) | data[3];
#endif  // M5Unit Scales (U108)
    rawADC = 0x01FFFFFF - rawADC1;                   // Additional weight on miniscale decreases ADC value
  }
  return rawADC;
}
#endif  // USE_I2C && USE_HX711_M5SCALES

/*********************************************************************************************/

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#include "tasmota_xsns_sensor/fish_hx_fault.h"
static FishHxFault HxFault;
static uint32_t HxTimeoutCount = 0;
static uint32_t HxInitCount = 0;
#endif

bool HxIsReady(uint16_t timeout) {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (HxFault.blocked(millis())) { return false; }
#endif

#if defined(USE_I2C) && defined(USE_HX711_M5SCALES)
  if (Hx->pin_dout == Hx->pin_sck) { 
    return HxM5Found();
  }
#endif  // USE_I2C && USE_HX711_M5SCALES

  // A reading can take up to 100 mS or 600mS after power on
  uint32_t start = millis();
  while ((digitalRead(Hx->pin_dout) == HIGH) && (millis() - start < timeout)) {
    yield();
  }
  return (digitalRead(Hx->pin_dout) == LOW);
}

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#include "tasmota_xsns_sensor/fish_hx_sample.h"
#include "tasmota_xsns_sensor/fish_hx_filter.h"
bool HxTryRead(long &raw) {
#else
long HxRead(void) {
#endif

#if defined(USE_I2C) && defined(USE_HX711_M5SCALES)
  if (Hx->pin_dout == Hx->pin_sck) { 
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
    if (!HxIsReady(0)) { return false; }
    raw = HxM5ReadRaw();
    return true;
#else
    return HxM5ReadRaw();
#endif
  }
#endif  // USE_I2C && USE_HX711_M5SCALES

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (!HxIsReady(0)) { return false; }
#else
  if (!HxIsReady(HX_TIMEOUT)) { return -1; }
#endif

  uint8_t data[3] = { 0 };
#if !defined(ESP8266) || !defined(USE_FISH_SUPERVISOR)
  uint8_t filler = 0x00;
#endif

  // pulse the clock pin 24 times to read the data
  data[2] = TasShiftIn(Hx->pin_dout, Hx->pin_sck, MSBFIRST);
  data[1] = TasShiftIn(Hx->pin_dout, Hx->pin_sck, MSBFIRST);
  data[0] = TasShiftIn(Hx->pin_dout, Hx->pin_sck, MSBFIRST);

  // set the channel and the gain factor for the next reading using the clock pin
  for (unsigned int i = 0; i < HX_GAIN_128; i++) {
    digitalWrite(Hx->pin_sck, HIGH);
#ifdef ESP32
    delayMicroseconds(1);
#endif
    digitalWrite(Hx->pin_sck, LOW);
#ifdef ESP32
    delayMicroseconds(1);
#endif
  }

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  raw = FishHxDecode24(data[2], data[1], data[0]);
  return true;
#else
  // Replicate the most significant bit to pad out a 32-bit signed integer
  if (data[2] & 0x80) { filler = 0xFF; }

  // Construct a 32-bit signed integer
  unsigned long value = ( static_cast<unsigned long>(filler) << 24
                        | static_cast<unsigned long>(data[2]) << 16
                        | static_cast<unsigned long>(data[1]) << 8
                        | static_cast<unsigned long>(data[0]) );

  return static_cast<long>(value);
#endif
}

/*********************************************************************************************/

void HxTareInit(void) {
  Hx->offset = (Settings->weight_user_tare != 0) ? Settings->weight_user_tare * Hx->scale : Settings->weight_offset;
  if (0 == Hx->offset) {
    Hx->tare_flg = true;
  }
}

void HxCalibrationStateTextJson(uint8_t msg_id) {
  char cal_text[30];

  Hx->calibrate_msg = msg_id;
  Response_P(S_JSON_SENSOR_INDEX_SVALUE, XSNS_34, GetTextIndexed(cal_text, sizeof(cal_text), Hx->calibrate_msg, kHxCalibrationStates));

  if (msg_id < HX_MSG_CAL_REMOVE) { MqttPublishPrefixTopicRulesProcess_P(RESULT_OR_STAT, PSTR("Sensor34")); }
}

void SetWeightDelta(void) {
  if (Settings->weight_change == 0) {
    // backwards compatible: restore old default value of 4 grams
    Hx->weight_delta = 4;
  }
  else if (Settings->weight_change > 100) {
    // map upper values 101-255 to
    Hx->weight_delta = (Settings->weight_change - 100) * 10 + 100;
  }
  else {
    // map 1..100 to 0..99 grams
    Hx->weight_delta = Settings->weight_change - 1;
  }
}

/*********************************************************************************************\
 * Supported commands for Sensor34:
 *
 * Sensor34                        - Show current settings
 * Sensor34 1                      - Reset display to 0
 * Sensor34 2                      - Start calibration
 * Sensor34 2 <weight in gram>     - Set reference weight and start calibration
 * Sensor34 2 <weight in gram> <precision> - Set reference weight with larger precision (1..10) and start calibration
 * Sensor34 3 <weight in gram>     - Set reference weight
 * Sensor34 4 <scale value>        - Set calibrated scale value
 * Sensor34 5 <weight in gram>     - Set max weight
 * Sensor34 6 <weight in decigram> - Set item weight
 * Sensor34 7                      - Save current weight to be used as start weight on restart (removed v11.0.0.7)
 * Sensor34 8 0                    - Disable JSON weight change message
 * Sensor34 8 1                    - Enable JSON weight change message
 * Sensor34 9 <weight code>        - Set minimum delta to trigger JSON message
 * Sensor34 10 0                   - Disable fixed tare and enable auto tare
 * Sensor34 10 1                   - Set fixed tare offset using current calibrated raw weight value
 * Sensor34 10 <weight in gram>    - Set fixed tare offset
 * Sensor34 11 0                   - Disable absolute weight conversion
 * Sensor34 11 <value A>           - Set A = a * 10^9 for raw to absolute weight conversion: y=a*x+b
 * Sensor34 12 <value B>           - Set B = b * 10^6 for raw to absolute weight conversion: y=a*x+b
\*********************************************************************************************/

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
void FishHxInvalidateSnapshot(void);
#endif
bool HxCommand(void) {
  bool serviced = true;
  bool show_parms = true;

  for (uint32_t ca = 0; ca < XdrvMailbox.data_len; ca++) {
    if ((' ' == XdrvMailbox.data[ca]) || ('=' == XdrvMailbox.data[ca])) { XdrvMailbox.data[ca] = ','; }
  }
  bool any_value = (ArgC() > 1);
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (any_value || XdrvMailbox.payload == 1 || XdrvMailbox.payload == 2) { FishHxInvalidateSnapshot(); }
#endif
  long value;
  char argument[XdrvMailbox.data_len];
  if (any_value) { 
    value = strtol(ArgV(argument, 2), nullptr, 10);
  }

  switch (XdrvMailbox.payload) {
    case 1:  // Reset scale
      if (0 == Settings->weight_user_tare) {
        Hx->tare_flg = true;
        Response_P(S_JSON_SENSOR_INDEX_SVALUE, XSNS_34, "Reset");
      }
      show_parms = false;
      break;
    case 2:  // Calibrate in gram and precision 1 to 10
      if (any_value) { 
        Settings->weight_reference = (value && (value < (Settings->weight_max * 1000))) ? value : HX_REFERENCE;
        if (ArgC() > 2) {
          value = strtol(ArgV(argument, 3), nullptr, 10);
          Settings->weight_precision = (value && (value <= 20)) ? value : HX711_CAL_PRECISION;
        }
      }
      Hx->scale = 1;                                 // Uncalibrated
      Hx->sample_count = 0;
      Hx->offset = 0;                                // Disable tare while calibrating
      Hx->calibrate_step = HX_CAL_START;
      Hx->calibrate_timer = 1;
//      HxCalibrationStateTextJson(HX_MSG_CAL_REMOVE);
      HxCalibrationStateTextJson(HX_MSG_CAL_REFERENCE);
      show_parms = false;
      break;
    case 3:  // WeightRef to user reference in gram
      if (any_value) { 
        Settings->weight_reference = (value && (value < (Settings->weight_max * 1000))) ? value : HX_REFERENCE;
      }
      break;
    case 4:  // WeightCal to user calculated value
      if (any_value) {
        Settings->weight_calibration = value;        // Allow zero for re-init
        Hx->scale = (value) ? Settings->weight_calibration : 1;  // Fix divide by zero
      }
      break;
    case 5:  // WeightMax in kg
      if (any_value) { 
        Settings->weight_max = (value) ? value : HX_MAX_WEIGHT / 1000;
      }
      break;
    case 6:  // WeightItem in gram
      if (any_value) { 
        Settings->weight_item = (unsigned long)(CharToFloat(ArgV(argument, 2)) * 10);
      }
      break;
//    case 7:  // WeightSave
//      Settings->energy_frequency_calibration = Hx->weight;
//      Response_P(S_JSON_SENSOR_INDEX_SVALUE, XSNS_34, PSTR(D_JSON_DONE));
//      show_parms = false;
//      break;
    case 8:  // Json on weight change
      if (any_value) { 
        Settings->SensorBits1.hx711_json_weight_change = value &1;
      }
      break;
    case 9:  // WeightDelta
      if (any_value) {
        Settings->weight_change = value;
        SetWeightDelta();
      }
      break;
    case 10:  // Fixed (user) tare
      if (any_value) {
        Settings->weight_user_tare = (1 == value) ? Hx->raw : value;
        HxTareInit();
        Hx->weight_diff = Hx->weight_delta +1;       // Force display of current weight
      }
      break;
    case 11:  // AbsoluteConversion, A
      if (any_value) { 
        Settings->weight_absconv_a = value;
      }
      break;
    case 12:  // AbsoluteConversion, B
      if (any_value) { 
        Settings->weight_absconv_b = value;
      }
      break;
  }

  if (show_parms) {
    char item[33];
    dtostrfd((float)Settings->weight_item / 10, 1, item);
    Response_P(PSTR("{\"Sensor34\":{\"" 
      D_JSON_WEIGHT_REF "\":%d,\"" D_JSON_WEIGHT_CAL "\":%d,\"" D_JSON_WEIGHT_PREC "\":%d,\"" 
      D_JSON_WEIGHT_MAX "\":%d,\""
      D_JSON_WEIGHT_ITEM "\":%s,\"" D_JSON_WEIGHT_CHANGE "\":\"%s\",\"" D_JSON_WEIGHT_DELTA "\":%d,\""
      D_JSON_WEIGHT_TARE "\":%d,\"" D_JSON_WEIGHT_ABSC_A "\":%d,\"" D_JSON_WEIGHT_ABSC_B "\":%d}}"),
      Settings->weight_reference, Settings->weight_calibration, Settings->weight_precision,
      Settings->weight_max * 1000,
	    item, GetStateText(Settings->SensorBits1.hx711_json_weight_change), Settings->weight_change,
      Settings->weight_user_tare, Settings->weight_absconv_a, Settings->weight_absconv_b);
  }

  return serviced;
}

/*********************************************************************************************/

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#include "tasmota_xsns_sensor/fish_hx_runtime.h"
static FishHxRuntime HxRuntime;
#include "tasmota_xsns_sensor/fish_hx_health.h"
static FishHxHealth HxHealth;
#include "tasmota_xsns_sensor/fish_hx_snapshot.h"
static FishHxSnapshot HxSnapshot;
#include "tasmota_xsns_sensor/fish_hx_stability.h"
static FishHxStability HxStability;
#include "tasmota_xsns_sensor/fish_hx_raw_snapshot.h"
static FishHxRawSnapshot HxRaw;
static FishHxCalibrationSession HxCalibration;
static bool HxCalibrationSafe() { return !(TasmotaGlobal.power & 1u); }
static FishHxCalibrationSession::Sample HxRawSample() {
  return HxRaw.get(millis(), Hx && !Hx->calibrate_step && !Hx->tare_flg && !HxFault.blocked(millis()));
}
static int32_t HxSignedGrams = 0;
void FishHxInvalidateSnapshot(void) {
  HxSnapshot.invalidate(); HxStability.reset(); HxRaw.invalidate();
  Hx->sample_count = 0;
  HxHealth.discardWindow();
}
FishWeightSnapshot FishGetWeightSnapshot(void) {
  const bool eligible = Hx && HxRuntime.fresh() && !Hx->calibrate_step && !Hx->tare_flg &&
    Settings->weight_calibration && Settings->weight_user_tare &&
    !Settings->weight_absconv_a && !Settings->weight_absconv_b && !HxFault.blocked(millis());
  return HxSnapshot.get(millis(), eligible, Hx ? Hx->weight : 0, Hx ? Hx->raw_absolute : 0);
}
#endif

long HxWeight(void) {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (!Hx || !HxRuntime.fresh()) { return 0; } // Legacy API, not a validity contract.
#endif
  return (Hx->calibrate_step < HX_CAL_FAIL) ? Hx->weight : 0;
}

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#include "tasmota_xsns_sensor/fish_hx_startup.h"
static FishHxStartup HxStartup;
#endif

void HxInit(void) {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  AddLog(LOG_LEVEL_INFO, PSTR("HX7: Init SCK used=%u pin=%d DAT used=%u pin=%d heap=%u"),
    (unsigned)PinUsed(GPIO_HX711_SCK), (int)Pin(GPIO_HX711_SCK),
    (unsigned)PinUsed(GPIO_HX711_DAT), (int)Pin(GPIO_HX711_DAT), (unsigned)ESP.getFreeHeap());
#endif
  uint32_t hx711_config = (PinUsed(GPIO_HX711_DAT) && PinUsed(GPIO_HX711_SCK)) ? 1 : 0;

#if defined(USE_I2C) && defined(USE_HX711_M5SCALES)
  uint32_t bus;
  if (!hx711_config && I2cEnabled(XI2C_89)) { 
    for (bus = 0; bus < MAX_I2C; bus++) {
      if (!I2cSetDevice(HX_SCALES_ADDR, bus)) { continue; }
      I2cSetActiveFound(HX_SCALES_ADDR, "M5Unit Scales", bus);
      hx711_config = 2;
      break;
    }
  }
#endif  // USE_I2C && USE_HX711_M5SCALES

  if (hx711_config > 0) {
    Hx = (Hx_t*)calloc(sizeof(Hx_t), 1);             // Need calloc to reset registers to 0/false
    if (nullptr == Hx) {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
      AddLog(LOG_LEVEL_INFO, PSTR("HX7: Init allocation failed"));
#endif
      return;
    }

//    Hx->calibrate_step = HX_CAL_END;               // HX_CAL_END = 0

#if defined(USE_I2C) && defined(USE_HX711_M5SCALES)
    if (2 == hx711_config) {
      Hx->pin_sck = bus;                             // If both are equal use M5Scale instead of HX711
      Hx->pin_dout = bus;
    } else {
#endif  // USE_I2C && USE_HX711_M5SCALES
      Hx->pin_sck = Pin(GPIO_HX711_SCK);
      Hx->pin_dout = Pin(GPIO_HX711_DAT);
      pinMode(Hx->pin_sck, OUTPUT);
      pinMode(Hx->pin_dout, INPUT);
      digitalWrite(Hx->pin_sck, LOW);
#if defined(USE_I2C) && defined(USE_HX711_M5SCALES)
    }
#endif  // USE_I2C && USE_HX711_M5SCALES

    SetWeightDelta();

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
    if (HxIsReady(0)) {
#else
    if (HxIsReady(8 * HX_TIMEOUT)) {
#endif
      if (!Settings->weight_max) { Settings->weight_max = HX_MAX_WEIGHT / 1000; }
      if (!Settings->weight_precision) { Settings->weight_precision = HX711_CAL_PRECISION; }
      if (!Settings->weight_calibration) { Settings->weight_calibration = HX_SCALE * Settings->weight_precision; }
      if (!Settings->weight_reference) { Settings->weight_reference = HX_REFERENCE; }
      Hx->scale = Settings->weight_calibration;
      HxTareInit();
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
      // A retry must not silently tare a loaded hopper.
      if (HxStartup.retried()) { Hx->tare_flg = false; }
#else
      HxRead();
#endif
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
      AddLog(LOG_LEVEL_INFO, PSTR("HX7: Init ready"));
#endif
    } else {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
      AddLog(LOG_LEVEL_INFO, PSTR("HX7: Init ready timeout config=%u"), (unsigned)hx711_config);
#endif
      free(Hx);
      Hx = nullptr;
    }
  }
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  else {
    AddLog(LOG_LEVEL_INFO, PSTR("HX7: Init no configured interface"));
  }
#endif
}

void HxEvery100mSecond(void) {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (Hx->sample_count > HX_SAMPLES) { return; }
#endif
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  long raw = 0;
  if (!HxTryRead(raw)) {
    if (HxRuntime.expired(millis())) {
      ++HxTimeoutCount;
      HxHealth.runtimeTimeout();
      AddLog(LOG_LEVEL_INFO, PSTR("HX7: Runtime timeout; retry in 5s"));
      HxRuntime.begin(millis());
      HxSnapshot.invalidate(); HxStability.reset(); HxRaw.invalidate();
      HxStartup.finish(millis(), false);
      free(Hx);
      Hx = nullptr;
    }
    return;
  }
  HxRuntime.sample(millis());
  HxHealth.observeRaw(raw);
#else
  long raw = HxRead();
  if (-1 == raw) { return; }
#endif

  if (Hx->sample_count < HX_SAMPLES) {               // Test for HxSaveBeforeRestart()
    Hx->reads[Hx->sample_count] = raw;
  }

  Hx->sample_count++;
  if (HX_SAMPLES == Hx->sample_count) {
    Hx->sample_count = 0;
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
    HxRuntime.window();
    HxHealth.freshWindow();
#endif
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
    static_assert(HX_SAMPLES == 10, "Fish filter requires ten samples");
    Hx->raw_absolute = FishHxTrimmedMean10(Hx->reads) * Settings->weight_precision;
#else
    // Sort HX_SAMPLES
    for (uint32_t i = 0; i < HX_SAMPLES; i++) {
      for (uint32_t j = i + 1; j < HX_SAMPLES; j++) {
        if (Hx->reads[j] > Hx->reads[i]) {
          std::swap(Hx->reads[i], Hx->reads[j]);
        }
      }
    }
    // Drop two lows and two highs from average
    long sum_raw = 0;
    for (uint32_t i = 2; i < HX_SAMPLES -2; i++) {
      sum_raw += Hx->reads[i];
    }
    Hx->raw_absolute = (sum_raw / (HX_SAMPLES -4)) * Settings->weight_precision;  // Uncalibrated value
#endif
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
    if (!Hx->calibrate_step && !Hx->tare_flg) HxRaw.publish(millis(), Hx->raw_absolute, Settings->weight_precision);
    else HxRaw.invalidate();
#endif
    Hx->raw = Hx->raw_absolute / Hx->scale;          // grams

    if ((0 == Settings->weight_user_tare) && Hx->tare_flg) {  // Reset scale based on current load
      Hx->tare_flg = false;
      Settings->weight_offset = Hx->raw_absolute;    // Save for restart use
      Hx->offset = Hx->raw_absolute;
    }

    long value = Hx->raw_absolute - Hx->offset;      // Uncalibrated value
    Hx->weight = value / Hx->scale;                  // grams
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
    HxSignedGrams = Hx->weight;
#endif
    if (Hx->weight < 0) {                            // We currently do not support negative weight
      Hx->weight = 0;
    }

    if (Hx->calibrate_step) {
      Hx->calibrate_timer--;

//      AddLog(LOG_LEVEL_DEBUG, PSTR("HX7: Step %d, weight %d, last %d, raw %d, empty %d"), Hx->calibrate_step, Hx->weight, Hx->last_weight, Hx->raw, Hx->raw_empty);

      if (HX_CAL_START == Hx->calibrate_step) {      // Skip reset just initiated
        if (0 == Hx->offset) {
          Hx->calibrate_step--;                      // HX_CAL_RESET
          Hx->last_weight = Hx->weight;              // Uncalibrated value
          Hx->raw_empty = Hx->raw;
        }
        Hx->calibrate_timer = HX_CAL_TIMEOUT * (10 / HX_SAMPLES);
      }
      else if (HX_CAL_RESET == Hx->calibrate_step) { // Wait for stable reset
        if (Hx->calibrate_timer) {
          if (Hx->weight < Hx->last_weight -100) {   // Load decrease detected
            Hx->last_weight = Hx->weight;
            Hx->raw_empty = Hx->raw;
//            HxCalibrationStateTextJson(HX_MSG_CAL_REFERENCE);
          }
          else if (Hx->weight > Hx->last_weight +100) {  // Load increase detected
            Hx->calibrate_step--;                    // HX_CAL_FIRST
            Hx->calibrate_timer = HX_CAL_TIMEOUT * (10 / HX_SAMPLES);
          }
        } else {
          Hx->calibrate_step = HX_CAL_FAIL;
        }
      }
      else if (HX_CAL_FIRST == Hx->calibrate_step) { // Wait for first reference weight
        if (Hx->calibrate_timer) {
          if (Hx->weight > Hx->last_weight +100) {
            Hx->calibrate_step--;                    // HX_CAL_DONE
          }
        } else {
          Hx->calibrate_step = HX_CAL_FAIL;
        }
      }
      else if (HX_CAL_DONE == Hx->calibrate_step) {  // Second stable reference weight
        if (Hx->weight > Hx->last_weight +100) {
          Hx->calibrate_step = HX_CAL_FINISH;        // Calibration done
          Settings->weight_offset = Hx->raw_empty;
          Hx->offset = Hx->raw_empty;
          Settings->weight_calibration = (Hx->weight - Hx->raw_empty) / Settings->weight_reference;  // 1 gram
          Hx->weight = 0;                            // Reset calibration value
          HxCalibrationStateTextJson(HX_MSG_CAL_DONE);
        } else {
          Hx->calibrate_step = HX_CAL_FAIL;
        }
      }
      if (HX_CAL_FAIL == Hx->calibrate_step) {       // Calibration failed
        Hx->calibrate_step--;                        // HX_CAL_FINISH
        HxTareInit();
        HxCalibrationStateTextJson(HX_MSG_CAL_FAIL);
      }
      if (HX_CAL_FINISH == Hx->calibrate_step) {     // Calibration finished
        Hx->calibrate_step--;                        // HX_CAL_LIMBO
        Hx->calibrate_timer = 3 * (10 / HX_SAMPLES);
        Hx->scale = Settings->weight_calibration;

        if (Settings->weight_user_tare != 0) {       // Re-enable fixed tare if needed
          Settings->weight_user_tare = Hx->raw_empty / Hx->scale;
          HxTareInit();
        }

      }
      if (!Hx->calibrate_timer) {
        Hx->calibrate_step = HX_CAL_END;             // End of calibration
        Hx->weight_diff = Hx->weight_delta +2;
      }
    } else {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
      HxSnapshot.publish(millis());
#endif
      if (Settings->SensorBits1.hx711_json_weight_change) {
        if (abs(Hx->weight - Hx->weight_diff) > Hx->weight_delta) {  // Use weight_delta threshold to decrease "ghost" weights
          Hx->weight_diff = Hx->weight;
          Hx->weight_changed = true;
        }
        else if (Hx->weight_changed && (abs(Hx->weight - Hx->weight_diff) < Hx->weight_delta)) {
          ResponseClear();
          ResponseAppendTime();
          HxShow(true);
          ResponseJsonEnd();
          MqttPublishTeleSensor();
          Hx->weight_changed = false;
        }
      }
    }
  }
}

void HxSaveBeforeRestart(void) {
  Hx->sample_count = HX_SAMPLES +1;                  // Stop updating Hx->weight
}

#ifdef USE_WEBSERVER
const char HTTP_HX711_WEIGHT[] PROGMEM =
  "{s}HX711 " D_WEIGHT "{m}%s " D_UNIT_KILOGRAM "{e}";  // {s} = <tr><th>, {m} = </th><td>, {e} = </td></tr>
const char HTTP_HX711_COUNT[] PROGMEM =
  "{s}HX711 " D_COUNT "{m}%d{e}";
const char HTTP_HX711_CAL[] PROGMEM =
  "{s}HX711 %s{m}{e}";
#endif  // USE_WEBSERVER

void HxShow(bool json) {
#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (!HxRuntime.fresh()) { return; }
#endif
  char scount[30] = { 0 };

  uint16_t count = 0;
  float weight = 0;
  if (Hx->calibrate_step < HX_CAL_FAIL) {
    if ((Settings->weight_absconv_a != 0) && (Settings->weight_absconv_b != 0)) {
      weight = (float)Settings->weight_absconv_a / 1e9 * Hx->raw_absolute + (float)Settings->weight_absconv_b / 1e6;
    }
    else {
      if (Hx->weight && Settings->weight_item) {
        count = (Hx->weight * 10) / Settings->weight_item;
        if (count > 1) {
          snprintf_P(scount, sizeof(scount), PSTR(",\"" D_JSON_COUNT "\":%d"), count);
        }
      }
      weight = (float)Hx->weight / 1000;             // kilograms
    }
  }
  char weight_chr[33];
  dtostrfd(weight, Settings->flag2.weight_resolution, weight_chr);

  if (json) {
    ResponseAppend_P(PSTR(",\"HX711\":{\"" D_JSON_WEIGHT "\":%s%s,\"" D_JSON_WEIGHT_RAW "\":%d,\"" D_JSON_WEIGHT_RAW_ABS "\":%d}"),
      weight_chr, scount, Hx->raw, Hx->raw_absolute);
#ifdef USE_WEBSERVER
  } else {
    WSContentSend_PD(HTTP_HX711_WEIGHT, weight_chr);
    if (count > 1) {
      WSContentSend_PD(HTTP_HX711_COUNT, count);
    }
    if (Hx->calibrate_step) {
      char cal_text[30];
      WSContentSend_PD(HTTP_HX711_CAL, GetTextIndexed(cal_text, sizeof(cal_text), Hx->calibrate_msg, kHxCalibrationStates));
    }
#endif  // USE_WEBSERVER
  }
}

#ifdef USE_WEBSERVER
#ifdef USE_HX711_GUI
/*********************************************************************************************\
 * Optional GUI
\*********************************************************************************************/

#define WEB_HANDLE_HX711 "s34"

const char HTTP_BTN_MENU_MAIN_HX711[] PROGMEM =
  "<p></p><form action='" WEB_HANDLE_HX711 "' method='get'><button name='reset'>" D_RESET_HX711 "</button></form>";

const char HTTP_FORM_HX711a[] PROGMEM =
  "<form method='post' action='" WEB_HANDLE_HX711 "'>"
  "<p><b>" D_REFERENCE_WEIGHT "</b> (" D_UNIT_KILOGRAM ")<br><input type='number' step='0.001' id='p1' placeholder='0' value='%s'></p>"
  "<br><button name='calibrate' type='submit'>" D_CALIBRATE "</button>"
  "</form>"
  "</fieldset><br><br>";
const char HTTP_FORM_HX711b[] PROGMEM =
  "<form method='post' action='" WEB_HANDLE_HX711 "'>"
  "<p><b>" D_ITEM_WEIGHT "</b> (" D_UNIT_KILOGRAM ")<br><input type='number' max='6.5535' step='0.0001' id='p2' placeholder='0.0' value='%s'></p>";

void HandleHxAction(void) {
  if (!HttpCheckPriviledgedAccess()) { return; }

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (HxCalibration.active()) { HandleConfiguration(); return; }
#endif
  AddLog(LOG_LEVEL_DEBUG, PSTR(D_LOG_HTTP D_CONFIGURE_HX711));

  char stemp1[32];

  if (Webserver->hasArg("save")) {
    WebGetArg("p2", stemp1, sizeof(stemp1));
    unsigned long weight_item = (!strlen(stemp1)) ? 0 : (unsigned long)(CharToFloat(stemp1) * 1000);
    snprintf_P(stemp1, sizeof(stemp1), PSTR("Sensor34 6,%d"), weight_item);  // WeightItem
    ExecuteWebCommand(stemp1);

    HandleConfiguration();
    return;
  }

  if (Webserver->hasArg("reset")) {
    snprintf_P(stemp1, sizeof(stemp1), PSTR("Sensor34 1"));  // Reset
    ExecuteWebCommand(stemp1);

    HandleRoot();  // Return to main screen
    return;
  }

  if (Webserver->hasArg("calibrate")) {
    WebGetArg("p1", stemp1, sizeof(stemp1));
    unsigned long weight_ref = (!strlen(stemp1)) ? 0 : (unsigned long)(CharToFloat(stemp1) * 1000);
    snprintf_P(stemp1, sizeof(stemp1), PSTR("Sensor34 2,%d"), weight_ref);  // Start calibration
    ExecuteWebCommand(stemp1);

    HandleRoot();  // Return to main screen
    return;
  }

  WSContentStart_P(PSTR(D_CONFIGURE_HX711));
  WSContentSendStyle();
  WSContentSend_P(HTTP_FIELDSET_LEGEND, PSTR(D_CALIBRATION));
  dtostrfd((float)Settings->weight_reference / 1000, 3, stemp1);
  WSContentSend_P(HTTP_FORM_HX711a, stemp1);
  WSContentSend_P(HTTP_FIELDSET_LEGEND, PSTR(D_HX711_PARAMETERS));
  dtostrfd((float)Settings->weight_item / 10000, 4, stemp1);
  WSContentSend_P(HTTP_FORM_HX711b, stemp1);
  WSContentSend_P(HTTP_FORM_END);
  WSContentSpaceButton(BUTTON_CONFIGURATION);
  WSContentStop();
}
#endif  // USE_HX711_GUI
#endif  // USE_WEBSERVER

/*********************************************************************************************\
 * Interface
\*********************************************************************************************/

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
#include "tasmota_xsns_sensor/fish_hx_endurance.h"
static FishHxEndurance HxEndurance;
#include "tasmota_xsns_sensor/fish_hx_stats.h"
static FishHxStats HxStats;
#include "tasmota_xsns_sensor/fish_hx_validation.h"
static uint32_t HxEndCal, HxEndRef, HxEndMax, HxEndPrec;
static int32_t HxEndTare;
static bool HxEndReady() {
  return Hx && HxRuntime.fresh() && !Hx->calibrate_step && !Hx->tare_flg && Settings->weight_user_tare;
}
static bool HxValidationReady() {
  const auto snapshot = FishGetWeightSnapshot();
  return FishHxValidation::range(snapshot, HxSignedGrams, uint32_t(Settings->weight_max) * 1000u) == FishHxValidation::Ok &&
    HxStability.stable() && HxSignedGrams >= 348 && HxSignedGrams <= 352;
}
static void HxEndAction(FishHxEndurance::Action action, uint32_t now) {
  if (action == FishHxEndurance::StartFault) { HxSnapshot.invalidate(); HxStability.reset(); HxRaw.invalidate(); HxFault.start(now, true); }
  if (action == FishHxEndurance::ClearFault) { HxFault.clear(); }
}
#endif

bool Xsns34(uint32_t function) {
  bool result = false;

#if defined(ESP8266) && defined(USE_FISH_SUPERVISOR)
  if (FUNC_EVERY_100_MSECOND == function) {
    HxFault.tick(millis());
    HxCalibration.tick(millis(), HxRawSample().available, HxCalibrationSafe());
    const auto snapshot = FishGetWeightSnapshot();
    const auto reason = FishHxValidation::range(snapshot, HxSignedGrams, uint32_t(Settings->weight_max) * 1000u);
    HxStability.update(reason == FishHxValidation::Ok, snapshot.sequence, HxSignedGrams);
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index && XdrvMailbox.payload == 113) {
    const auto snapshot = FishGetWeightSnapshot();
    const auto reason = FishHxValidation::range(snapshot, HxSignedGrams, uint32_t(Settings->weight_max) * 1000u);
    auto stability = HxStability;
    stability.update(reason == FishHxValidation::Ok, snapshot.sequence, HxSignedGrams);
    const bool calibrated = Settings->weight_calibration && Settings->weight_user_tare &&
      Settings->weight_precision && Settings->weight_precision <= 20 &&
      !Settings->weight_absconv_a && !Settings->weight_absconv_b;
    const auto health = HxHealth.get(reason, calibrated, HxFault.blocked(millis()),
      !Hx && HxInitCount == 0, HxCalibration.active() || (Hx && (Hx->calibrate_step || Hx->tare_flg)), stability.stable());
    Response_P(PSTR("{\"FishHxHealth\":{\"State\":%u,\"Flags\":%u,\"Available\":%u,\"Valid\":%u,\"Stable\":%u,\"AgeMs\":%u,\"StartupTimeouts\":%u,\"RuntimeTimeouts\":%u}}"),
      unsigned(health.state), unsigned(health.flags), unsigned(snapshot.available), unsigned(health.valid),
      unsigned(health.stable), snapshot.ageMs, HxHealth.startupCount, HxTimeoutCount);
    return true;
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index && XdrvMailbox.payload == 102) {
    const FishWeightSnapshot snapshot = FishGetWeightSnapshot();
    const uint32_t maxGrams = uint32_t(Settings->weight_max) * 1000u;
    const int32_t signedGrams = snapshot.available ? HxSignedGrams : 0;
    const auto reason = FishHxValidation::range(snapshot, signedGrams, maxGrams);
    const bool valid = reason == FishHxValidation::Ok;
    auto stability = HxStability;
    stability.update(valid, snapshot.sequence, signedGrams);
    Response_P(PSTR("{\"FishWeightValidation\":{\"Available\":%u,\"Valid\":%u,\"Reason\":%u,\"WeightGrams\":%d,\"TimestampMs\":%u,\"Sequence\":%u,\"AgeMs\":%u,\"RangeChecked\":%u,\"StabilityChecked\":%u,\"Stable\":%u,\"StableSamples\":%u,\"SpanGrams\":%u,\"SignedGrams\":%d,\"MaxGrams\":%u}}"),
      unsigned(snapshot.available), unsigned(valid), unsigned(reason), valid ? snapshot.weightGrams : 0,
      snapshot.timestampMs, snapshot.sequence, snapshot.ageMs,
      unsigned(FishHxValidation::check(snapshot) == FishHxValidation::Ok && maxGrams && maxGrams <= INT32_MAX), unsigned(valid && stability.count() == 3), unsigned(valid && stability.stable()), unsigned(stability.count()), stability.span(), signedGrams, maxGrams);
    return true;
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index) {
    const int cmd = XdrvMailbox.payload;
    if (cmd >= 106 && cmd <= 112) {
      const uint32_t now = millis();
      const auto sample = HxRawSample();
      const bool safe = HxCalibrationSafe();
      HxCalibration.tick(now, sample.available, safe);
      bool accepted = true;
      if (cmd == 106) {
        // Strict decimal grammar: command followed by one space/comma and mass.
        const char *p = XdrvMailbox.data;
        while (*p >= '0' && *p <= '9') ++p;
        uint32_t mass = 0;
        bool valid = (*p == ' ' || *p == ',');
        if (valid) ++p;
        valid = valid && *p >= '0' && *p <= '9';
        while (valid && *p >= '0' && *p <= '9') {
          if (mass > (UINT32_MAX - uint32_t(*p-'0')) / 10u) { valid = false; break; }
          mass = mass*10u + uint32_t(*p++-'0');
        }
        accepted = valid && !*p && !HxEndurance.active() && HxStats.phase != 1 &&
          HxCalibration.start(now, Settings->weight_precision, mass, Settings->weight_max, sample, safe);
      } else if (cmd == 108 || cmd == 109) {
        const auto expected = cmd == 108 ? FishHxCalibrationSession::Phase::WaitZero : FishHxCalibrationSession::Phase::WaitReference;
        accepted = HxCalibration.phase() == expected && HxCalibration.capture(now, sample, safe);
      } else if (cmd == 110) { accepted = HxCalibration.cancel(); }
      else if (cmd == 112) {
        FishHxCalibration::Candidate next{};
        uint32_t reference = 0;
        accepted = !strcmp(XdrvMailbox.data, "112") && sample.available && sample.stable && safe &&
          !HxEndurance.active() && HxStats.phase != 1 &&
          !Settings->weight_absconv_a && !Settings->weight_absconv_b &&
          HxCalibration.commitCandidate(Settings->weight_precision, Settings->weight_max, reference, next);
        if (accepted) {
          accepted = HxCalibration.acknowledgeCommit(now, sample.available, safe);
          if (accepted) {
            Settings->weight_reference = reference;
            Settings->weight_calibration = next.factor;
            Settings->weight_user_tare = next.tare;
            Settings->weight_offset = next.offset;
            Hx->scale = next.factor;
            Hx->offset = next.offset;
            FishHxInvalidateSnapshot();
            HxRuntime.begin(millis());
            SettingsSave(0); // Native void API: request, not verified durable write.
          }
        }
      }
      FishHxCalibration::Candidate candidate{};
      const bool ready = HxCalibration.candidate(candidate);
      Response_P(PSTR("{\"FishCalibration\":{\"Accepted\":%u,\"Phase\":%u,\"Failure\":%u,\"Error\":%u,\"Available\":%u,\"Stable\":%u,\"Raw\":%d,\"Sequence\":%u,\"CandidateReady\":%u,\"Factor\":%u,\"Tare\":%d,\"Offset\":%d}}"),
        unsigned(accepted), unsigned(HxCalibration.phase()), unsigned(HxCalibration.failure()), unsigned(HxCalibration.error()),
        unsigned(sample.available), unsigned(sample.stable), sample.raw, sample.sequence, unsigned(ready), candidate.factor, candidate.tare, candidate.offset);
      return true;
    }
    if (HxCalibration.active() && cmd != 90 && cmd != 96 &&
        !(cmd == 3 && !strcmp(XdrvMailbox.data, "3"))) {
      Response_P(PSTR("{\"FishCalibration\":\"Busy\"}")); return true;
    }
  }
  if (FUNC_EVERY_100_MSECOND == function && HxStats.phase == 1) {
    HxStats.tick(millis(), FishGetWeightSnapshot(), ESP.getFreeHeap());
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index &&
      XdrvMailbox.payload >= 97 && XdrvMailbox.payload <= 101) {
    const int cmd = XdrvMailbox.payload;
    if (cmd == 97 || cmd == 100 || cmd == 101) {
      if (HxEndurance.active() || !FishGetWeightSnapshot().available ||
          !HxStats.start(millis(), cmd == 97 ? 120000u : cmd == 100 ? 300000u : 1800000u, ESP.getFreeHeap())) {
        Response_P(PSTR("{\"FishHxStats\":\"Rejected\"}")); return true;
      }
    } else if (cmd == 99) { HxStats.stop(); }
    Response_P(PSTR("{\"FishHxStats\":{\"Phase\":%u,\"Count\":%u,\"UnavailablePolls\":%u,\"Min\":%d,\"Max\":%d,\"MeanMilliGrams\":%d,\"VarianceMilliGram2\":%u,\"First\":%d,\"Last\":%d,\"MinIntervalMs\":%u,\"MaxIntervalMs\":%u,\"MaxAgeMs\":%u,\"MinHeapBytes\":%u,\"StateBytes\":%u}}"),
      unsigned(HxStats.phase), HxStats.count, HxStats.unavailable, HxStats.minimum, HxStats.maximum,
      int32_t(HxStats.mean > 2147483.0 ? 2147483647.0 : HxStats.mean < -2147483.0 ? -2147483648.0 : HxStats.mean * 1000.0),
      uint32_t(HxStats.count ? (HxStats.m2 / HxStats.count * 1000.0 > 4294967295.0 ? 4294967295.0 : HxStats.m2 / HxStats.count * 1000.0) : 0.0),
      HxStats.first, HxStats.last, HxStats.minInterval, HxStats.maxInterval, HxStats.maxAge, HxStats.minHeap, unsigned(sizeof(HxStats)));
    return true;
  }
  if (HxStats.phase == 1 && FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index &&
      XdrvMailbox.payload != 90 && XdrvMailbox.payload != 96) {
    Response_P(PSTR("{\"FishHxStats\":\"Busy\"}")); return true;
  }
  if (FUNC_EVERY_100_MSECOND == function && HxEndurance.active()) {
    const uint32_t now = millis();
    HxEndAction(HxEndurance.tick(now, HxEndurance.validation ? HxValidationReady() : HxEndReady(), !Hx, HxTimeoutCount, HxInitCount,
      ESP.getFreeHeap(), HxEndCal == Settings->weight_calibration && HxEndRef == Settings->weight_reference &&
      HxEndMax == Settings->weight_max && HxEndPrec == Settings->weight_precision && HxEndTare == Settings->weight_user_tare &&
      (!HxEndurance.validation || (!Settings->weight_absconv_a && !Settings->weight_absconv_b)),
      !FishGetWeightSnapshot().available && HxStability.count() == 0), now);
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index &&
      ((XdrvMailbox.payload >= 93 && XdrvMailbox.payload <= 95) ||
       (XdrvMailbox.payload >= 103 && XdrvMailbox.payload <= 105))) {
    if (XdrvMailbox.payload == 93 || XdrvMailbox.payload == 103) {
      const bool validate = XdrvMailbox.payload == 103;
      if (!HxEndurance.start(millis(), ESP.getFreeHeap(), (validate ? HxValidationReady() : HxEndReady()) && !HxFault.blocked(millis()), validate)) {
        Response_P(PSTR("{\"FishHxRegression\":\"Rejected\"}")); return true;
      }
      HxEndCal = Settings->weight_calibration; HxEndRef = Settings->weight_reference;
      HxEndMax = Settings->weight_max; HxEndPrec = Settings->weight_precision; HxEndTare = Settings->weight_user_tare;
    } else if ((XdrvMailbox.payload == 95 || XdrvMailbox.payload == 105)) { HxEndAction(HxEndurance.stop(), millis()); }
    if (XdrvMailbox.payload >= 103) {
      Response_P(PSTR("{\"FishWeightRegression\":{\"Phase\":%u,\"Completed\":%u,\"Target\":100,\"Error\":%u,\"ValidationMode\":%u,\"MinHeapBytes\":%u,\"MaxStableRecoveryMs\":%u}}"),
        unsigned(HxEndurance.phase), unsigned(HxEndurance.completed), unsigned(HxEndurance.error), unsigned(HxEndurance.validation), HxEndurance.minHeap, HxEndurance.maxRecovery);
      return true;
    }
    Response_P(PSTR("{\"FishHxRegression\":{\"Phase\":%u,\"Completed\":%u,\"Target\":100,\"MinHeapBytes\":%u,\"MaxRecoveryMs\":%u}}"),
      unsigned(HxEndurance.phase), unsigned(HxEndurance.completed), HxEndurance.minHeap, HxEndurance.maxRecovery);
    return true;
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index && XdrvMailbox.payload == 96) {
    const FishWeightSnapshot snapshot = FishGetWeightSnapshot();
    Response_P(PSTR("{\"FishWeightSnapshot\":{\"Available\":%u,\"WeightGrams\":%d,\"Raw\":%d,\"TimestampMs\":%u,\"Sequence\":%u,\"AgeMs\":%u}}"),
      unsigned(snapshot.available), snapshot.weightGrams, snapshot.raw, snapshot.timestampMs, snapshot.sequence, snapshot.ageMs);
    return true;
  }
  if (HxEndurance.active() && FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index && XdrvMailbox.payload != 90) {
    Response_P(PSTR("{\"FishHxRegression\":\"Busy\"}")); return true;
  }
  if (FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index &&
      XdrvMailbox.payload >= 90 && XdrvMailbox.payload <= 92) {
    if (XdrvMailbox.payload == 91) {
      if (!Hx || !HxRuntime.fresh() || Hx->calibrate_step || Hx->tare_flg ||
          !Settings->weight_user_tare || HxFault.blocked(millis())) {
        Response_P(PSTR("{\"FishHxFault\":\"Rejected\"}"));
        return true;
      }
      HxSnapshot.invalidate(); HxStability.reset(); HxRaw.invalidate();
      HxFault.start(millis());
    } else if (XdrvMailbox.payload == 92) {
      HxFault.clear();
    }
    Response_P(PSTR("{\"FishHxStatus\":{\"Injected\":%u,\"Initialized\":%u,\"WindowReady\":%u,\"Timeouts\":%u,\"Inits\":%u}}"),
      unsigned(HxFault.blocked(millis())), unsigned(Hx != nullptr),
      unsigned(Hx && HxRuntime.fresh()), HxTimeoutCount, HxInitCount);
    return true;
  }
  if (HxFault.blocked(millis()) && FUNC_COMMAND_SENSOR == function && XSNS_34 == XdrvMailbox.index) {
    Response_P(PSTR("{\"FishHxFault\":\"Diagnostic fault active\"}"));
    return true;
  }
  if (!Hx && FUNC_EVERY_100_MSECOND == function && TasmotaGlobal.uptime >= 2 &&
      PinUsed(GPIO_HX711_DAT) && PinUsed(GPIO_HX711_SCK)) {
    const uint32_t now = millis();
    if (HxStartup.begin(now)) {
      pinMode(Pin(GPIO_HX711_SCK), OUTPUT);
      digitalWrite(Pin(GPIO_HX711_SCK), LOW);
      pinMode(Pin(GPIO_HX711_DAT), INPUT);
      AddLog(LOG_LEVEL_INFO, PSTR("HX7: Startup waiting"));
    }
    const bool was_waiting = HxStartup.waiting();
    if (HxStartup.poll(now, !HxFault.blocked(now) && digitalRead(Pin(GPIO_HX711_DAT)) == LOW)) {
      HxInit();
      HxStartup.finish(now, Hx != nullptr);
      if (Hx) { HxHealth.initialized(); ++HxInitCount; HxRuntime.begin(millis()); HxSnapshot.invalidate(); HxStability.reset(); HxRaw.invalidate(); }
    } else if (was_waiting && !HxStartup.waiting()) {
      HxHealth.startupTimeout();
      AddLog(LOG_LEVEL_INFO, PSTR("HX7: Startup timeout; retry in 5s"));
    }
    return false;
  }
  if (Hx) {
#else
  if (FUNC_EVERY_SECOND == function) {
    if (2 == TasmotaGlobal.uptime) {                 // Fix power on init
      HxInit();
    }
  }
  else if (Hx) {
#endif
    switch (function) {
      case FUNC_EVERY_100_MSECOND:
        HxEvery100mSecond();
        break;
      case FUNC_COMMAND_SENSOR:
        if (XSNS_34 == XdrvMailbox.index) {
          result = HxCommand();
        }
        break;
      case FUNC_JSON_APPEND:
        HxShow(1);
        break;
      case FUNC_SAVE_BEFORE_RESTART:
        HxSaveBeforeRestart();
        break;
#ifdef USE_WEBSERVER
      case FUNC_WEB_SENSOR:
        HxShow(0);
        break;
#ifdef USE_HX711_GUI
      case FUNC_WEB_ADD_MAIN_BUTTON:
        if (0 == Settings->weight_user_tare) {       // Allow reset scale when no user tare is defined
          WSContentSend_P(HTTP_BTN_MENU_MAIN_HX711);
        }
        break;
      case FUNC_WEB_ADD_BUTTON:
        WSContentSend_P(HTTP_FORM_BUTTON, PSTR(WEB_HANDLE_HX711), PSTR(D_CONFIGURE_HX711));
        break;
      case FUNC_WEB_ADD_HANDLER:
        WebServer_on(PSTR("/" WEB_HANDLE_HX711), HandleHxAction);
        break;
#endif  // USE_HX711_GUI
#endif  // USE_WEBSERVER
    }
  }
  return result;
}

#endif  // USE_HX711
