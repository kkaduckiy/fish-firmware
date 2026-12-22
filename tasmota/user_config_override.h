/*
  user_config_override.h - user configuration overrides my_user_config.h for Tasmota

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

#ifndef _USER_CONFIG_OVERRIDE_H_
#define _USER_CONFIG_OVERRIDE_H_

/*****************************************************************************************************\
 * USAGE:
 *   To modify the stock configuration without changing the my_user_config.h file:
 *   (1) copy this file to "user_config_override.h" (It will be ignored by Git)
 *   (2) define your own settings below
 *
 ******************************************************************************************************
 * ATTENTION:
 *   - Changes to SECTION1 PARAMETER defines will only override flash settings if you change define CFG_HOLDER.
 *   - Expect compiler warnings when no ifdef/undef/endif sequence is used.
 *   - You still need to update my_user_config.h for major define USE_MQTT_TLS.
 *   - All parameters can be persistent changed online using commands via MQTT, WebConsole or Serial.
\*****************************************************************************************************/

// -- Project -------------------------------------


#undef  PROJECT
#define PROJECT                "FishTasmotaDev"       // PROJECT is used as the default topic delimiter

#undef SAVE_STATE
#define SAVE_STATE             false             // [SetOption0] Save changed power state to Flash (false = disable, true = enable)

#undef USER_TEMPLATE
#define USER_TEMPLATE "{\"NAME\":\"TTGO T12\",\"GPIO\":[1,1,1,1,608,640,0,0,32,34,33,1,1,1],\"FLAG\":0,\"BASE\":18}"  // [Template] Set JSON template

// -- Wifi ----------------------------------------
#undef WIFI_IP_ADDRESS
#define WIFI_IP_ADDRESS        "192.168.10.191"   // [IpAddress1] Set to 0.0.0.0 for using DHCP or enter a static IP address

#undef WIFI_GATEWAY
#define WIFI_GATEWAY           "192.168.10.1"     // If not using DHCP set Gateway IP address

#undef WIFI_SUBNETMASK
#define WIFI_SUBNETMASK        "255.255.255.0"   // [IpAddress3] If not using DHCP set Network mask

#undef WIFI_DNS
#define WIFI_DNS               "192.168.10.1"     // [IpAddress4] If not using DHCP set DNS1 IP address (might be equal to WIFI_GATEWAY)

#undef WIFI_DNS2
#define WIFI_DNS2              "8.8.8.8"         // [IpAddress5] If not using DHCP set DNS2 IP address (might be equal to WIFI_GATEWAY)

#undef STA_SSID1
#define STA_SSID1              "MikroTik-2B23FB" // [Ssid1] Wi-Fi SSID

#undef STA_PASS1
#define STA_PASS1              "2100510049"      // [Password1] Wi-Fi password

// -- MQTT ----------------------------------------
#undef  MQTT_HOST
#define MQTT_HOST              "192.168.10.172"   // [MqttHost]

#undef  MQTT_PORT
#define MQTT_PORT              1884 

// -- MQTT topics ---------------------------------
#undef  MQTT_CLIENT_ID
#define MQTT_CLIENT_ID         WIFI_IP_ADDRESS   // [Topic] unique MQTT device topic including (part of) device MAC address

// -- HTTP ----------------------------------------
#undef  FRIENDLY_NAME
#define FRIENDLY_NAME          WIFI_IP_ADDRESS   // [FriendlyName] Friendlyname up to 32 characters used by webpages and Alexa

// -- Application ---------------------------------
#undef  APP_TIMEZONE
#define APP_TIMEZONE           3                 // [Timezone] +1 hour (Amsterdam) (-13 .. 14 = hours from UTC, 99 = use TIME_DST/TIME_STD)

#undef  APP_POWERON_STATE
#define APP_POWERON_STATE      POWER_ALL_OFF     // [PowerOnState] Power On Relay state
                                                 //   (POWER_ALL_OFF, POWER_ALL_ON, POWER_ALL_SAVED_TOGGLE, POWER_ALL_SAVED, POWER_ALL_ALWAYS_ON, POWER_ALL_OFF_PULSETIME_ON)

// -- HTTP ----------------------------------------
#undef WEB_PASSWORD
#define WEB_PASSWORD           "NBDZHub7zu4jPGZz"// [WebPassword] Web server Admin mode Password for WEB_USERNAME (empty string = Disable)

// -- Localization --------------------------------
#undef MY_LANGUAGE
#define MY_LANGUAGE            ru_RU           // Russian in Russia

// ---------------------------------------------------------------------------
// HX711 (весы)
// ---------------------------------------------------------------------------
#undef USE_HX711
#define USE_HX711   // HX711 - Load cell as used in a scale

// Fish: native C++ driver, no scripting or rules
#undef USE_SCRIPT
#undef USE_SCRIPT_FATFS
#undef SUPPORT_MQTT_EVENT
#undef USE_RULES

// Optional but recommended on ESP8266 4MB: store scripts/files
#ifndef USE_UFILESYS
#define USE_UFILESYS  // recommended for ESP8266 4MB (store scripts/files)
#endif

// -- uDisplay descriptor (compile-in alternative to display.ini / Rule3) -----
// Descriptor below matches SH1106_display.ini / common Rule3 setup for SH1106 128x64 @ I2C 0x3C.
#undef DSP_ROM_DESC
#define DSP_ROM_DESC \
    ":H,SH1106,128,64,1,I2C,3c,*,*,*\n" \
    ":S,0,2,1,0,30,20\n" \
    ":I\n" \
    "AE\n" \
    "D5,80\n" \
    "A8,3f\n" \
    "D3,00\n" \
    "40\n" \
    "AD,8B\n" \
    "20,00\n" \
    "A1\n" \
    "C8\n" \
    "DA,12\n" \
    "81,CF\n" \
    "D9,F1\n" \
    "DB,40\n" \
    "A4\n" \
    "A6\n" \
    "AF\n" \
    ":o,AE\n" \
    ":O,AF\n" \
    ":A,00,10,40,00,02\n" \
    ":i,A6,A7\n" \
    "#\n"

// I2C is required for SH1106 (address 0x3C in your setup)
#undef  USE_I2C
#define USE_I2C

// Universal Display Driver (uDisplay)
#ifndef USE_UNIVERSAL_DISPLAY
#define USE_UNIVERSAL_DISPLAY
#endif

// Display subsystem
#undef  USE_DISPLAY
#define USE_DISPLAY

// Fish: disable FTP, preserve LittleFS
#undef USE_FTP

// Fish: compile MQTT TLS support; runtime settings remain unchanged.
#ifndef USE_MQTT_TLS
#define USE_MQTT_TLS
#endif

// Fish Enterprise MQTT TLS trust anchor
#define INCLUDE_LOCAL_CERT

// Trust only the private Fish CA
#define OMIT_LETS_ENCRYPT_CERT
#define OMIT_AWS_CERT

// Fish FW 0.3.0
#undef USER_TEMPLATE

#define USER_TEMPLATE \
    "{\"NAME\":\"TTGO T12\",\"GPIO\":[5730,2176,256,2208,608,640,0,0,32,34,33,0,0,0],\"FLAG\":0,\"BASE\":18}"

#define USE_FISH_SUPERVISOR

#endif  // _USER_CONFIG_OVERRIDE_H_
