// Verschillen tussen de twee borden op een plek. Kies in de Arduino IDE het board:
//   "LOLIN(WEMOS) D1 R2 & mini"  -> ESP8266-klok met HT1632C LED-panelen en knoppen
//   "ESP32 Dev Module"           -> CYD (ESP32-2432S028R) met TFT-scherm en touch
// De rest van de code is voor beide borden gelijk.
#pragma once

#if defined(ESP32)
  #define BOARD_CYD 1
  #include <WiFi.h>
  #include <esp_wifi.h>                  // opgeslagen WiFi-gegevens lezen
  #include "esp_sntp.h"                  // melding als SNTP de tijd gezet heeft
  #include <WebServer.h>
  #include <ESPmDNS.h>
  #include <Update.h>
  #include <SPI.h>
  #include <TFT_eSPI.h>                  // instellingen: User_Setup.h van de TFT_eSPI-bibliotheek
  #include <XPT2046_Touchscreen.h>
  typedef WebServer PlatWebServer;
  #define BOARD_MODEL "ESP32-2432S028R (CYD)"
#elif defined(ESP8266)
  #define BOARD_CYD 0
  #include <ESP8266WiFi.h>
  #include <coredecls.h>                 // settimeofday_cb
  #include <ESP8266WebServer.h>
  #include <ESP8266mDNS.h>
  extern "C" {
  #include <user_interface.h>            // opgeslagen WiFi-gegevens lezen
  }
  #include <Updater.h>
  typedef ESP8266WebServer PlatWebServer;
  #define BOARD_MODEL "Wemos D1 mini"
#else
  #error "Kies als board een ESP8266 (Wemos D1 mini) of een ESP32 (ESP32 Dev Module)"
#endif

// Lijst (rand) rond de klok op het CYD-scherm; keuze in de webinterface, bewaard in wx._p[0]
#define FRAME_COUNT 6
static const char *const FRAME_NAMES[FRAME_COUNT] = {
  "Geen", "Dunne lijn", "Dubbele lijn", "Houten lijst", "Metalen lijst", "LED-paneel" };
// LED-kleuren van het nagebootste paneel op de CYD (0 = amber, zoals het origineel)
#define LED_COLOR_COUNT 10
static const char *const LED_COLOR_NAMES[LED_COLOR_COUNT] = {
  "Amber", "Rood", "Groen (Sure-paneel)", "Warm wit", "IJsblauw", "Cyaan", "Paars", "Roze", "Goud", "Regenboog" };
#if BOARD_CYD
#define LIJST_JS ",'lijst','titel','ledkleur','tik0','tik1','tik2','tik3'"   // de keuzevelden in de webinterface (live opslaan)
// Aanraken (v15.83): per gebaar een actie, in te stellen op de webpagina en in Home Assistant.
// Gebaren: 0 = tik links, 1 = tik rechts, 2 = dubbele tik, 3 = vasthouden (TOUCH_LONG_MS). In een menu
// werkt de touch zoals altijd (links = A, rechts = B).
enum { TACT_NONE, TACT_A, TACT_B, TACT_HA, TACT_TIMER_STOP, TACT_COUNT };
static const char *const TOUCH_ACT_NAMES[TACT_COUNT] = {
  "Niets", "Knop A", "Knop B", "Home Assistant-scherm", "Timer stoppen" };
#define TOUCH_GESTURES 4
static const char *const TOUCH_GESTURE_NAMES[TOUCH_GESTURES] = {
  "Tik links", "Tik rechts", "Dubbele tik", "Vasthouden" };
static const uint8_t TOUCH_ACT_DEFAULT[TOUCH_GESTURES] = { TACT_A, TACT_B, TACT_TIMER_STOP, TACT_HA };
// Hardwareknoppen op een MCP23017 (v15.92, zie hwkeys.ino). Namen zoals in de lijst op de webpagina.
enum { HW_UP, HW_DOWN, HW_LEFT, HW_RIGHT, HW_OK, HW_BACK, HW_VOLUP, HW_VOLDOWN, HW_F1, HW_F2, HW_F3, HW_F4, HW_F5, HW_F6, HW_KEYS };
static const char *const HW_KEY_NAMES[HW_KEYS] = {
  "omhoog", "omlaag", "links", "rechts", "ok", "terug", "vol+", "vol-", "f1", "f2", "f3", "f4", "f5", "f6" };
#else
#define LIJST_JS ""
#endif

static inline uint32_t plat_chip_id() {
#if BOARD_CYD
  return (uint32_t)((ESP.getEfuseMac() >> 24) & 0xFFFFFF);
#else
  return ESP.getChipId() & 0xFFFFFF;
#endif
}

static inline uint32_t plat_max_block() {
#if BOARD_CYD
  return ESP.getMaxAllocHeap();
#else
  return ESP.getMaxFreeBlockSize();
#endif
}

static inline uint32_t plat_random() {
#if BOARD_CYD
  return esp_random();
#else
  return ESP.random();
#endif
}

static inline void plat_set_hostname(const char *h) {
#if BOARD_CYD
  WiFi.setHostname(h);
#else
  WiFi.hostname(h);
#endif
}

static inline void plat_mdns_stop() {
#if BOARD_CYD
  MDNS.end();
#else
  MDNS.close();
#endif
}

static inline void plat_mdns_update() {
#if !BOARD_CYD
  MDNS.update();                         // ESP32 doet dit zelf
#endif
}

static inline bool plat_update_begin() {
#if BOARD_CYD
  return Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH);
#else
  uint32_t space = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
  return Update.begin(space, U_FLASH);
#endif
}

// Webpagina: waarschuwen als de bestandsnaam bij het andere board lijkt te horen (de klok controleert het daarna ook zelf)
#if BOARD_CYD
#define FW_NAME_CHECK_JS "if(/wemos|d1_mini/.test(fn)&&!confirm('Deze bestandsnaam lijkt op firmware voor de Wemos. Dit is de CYD. Toch versturen?'))return;"
#else
#define FW_NAME_CHECK_JS "if(/cyd|esp32/.test(fn)&&!confirm('Deze bestandsnaam lijkt op firmware voor de CYD. Dit is de Wemos. Toch versturen?'))return;"
#endif

// Past dit firmwarebestand bij dit board? Kijkt naar het begin van de .bin (minstens 36 bytes).
// Geeft NULL als het goed is, anders de reden.
//  - beide: byte 0 = 0xE9 (ESP-image)
//  - startadres (bytes 4-7): ESP8266 0x4010xxxx, ESP32 0x4008xxxx-0x400Bxxxx
//  - ESP32-app: bytes 32-35 = 0xABCD5432 (app-beschrijving); een bootloader- of merged-bestand heeft die niet
static const char *plat_check_image(const uint8_t *b, size_t n) {
  if (n < 36) return "bestand te klein";
  if (b[0] != 0xE9) return "geen firmwarebestand (gebruik de .bin zonder 'merged' of 'bootloader' in de naam)";
  uint32_t entry = (uint32_t)b[4] | ((uint32_t)b[5] << 8) | ((uint32_t)b[6] << 16) | ((uint32_t)b[7] << 24);
  bool is8266 = (entry >> 16) == 0x4010;
  bool is32 = entry >= 0x40080000UL && entry < 0x400C0000UL;
#if BOARD_CYD
  if (is8266) return "dit is firmware voor de Wemos (ESP8266), niet voor de CYD";
  if (!is32) return "dit is geen ESP32-firmware";
  if (!(b[32] == 0x32 && b[33] == 0x54 && b[34] == 0xCD && b[35] == 0xAB))
    return "dit is geen ESP32-programma (bootloader of ander bestand?)";
#else
  if (is32) return "dit is firmware voor de CYD (ESP32), niet voor de Wemos";
  if (!is8266) return "dit is geen ESP8266-firmware";
#endif
  return nullptr;
}

// Opgeslagen WiFi-gegevens (uit flash) lezen. ssid: 33 bytes, pass: 65 bytes.
static bool wifi_saved_credentials(char *ssid, char *pass) {
  ssid[0] = 0; pass[0] = 0;
#if BOARD_CYD
  bool wasOff = (WiFi.getMode() == WIFI_OFF);
  if (wasOff) WiFi.mode(WIFI_STA);        // uitlezen kan alleen als de WiFi-driver draait
  wifi_config_t c;
  bool ok = esp_wifi_get_config(WIFI_IF_STA, &c) == ESP_OK;
  if (ok) {
    memcpy(ssid, c.sta.ssid, 32); ssid[32] = 0;
    memcpy(pass, c.sta.password, 64); pass[64] = 0;
  }
  if (wasOff) WiFi.mode(WIFI_OFF);
#else
  struct station_config c;
  bool ok = wifi_station_get_config_default(&c);
  if (ok) {
    memcpy(ssid, c.ssid, 32); ssid[32] = 0;
    memcpy(pass, c.password, 64); pass[64] = 0;
  }
#endif
  return ok && ssid[0] != 0;
}

// Wist de opgeslagen WiFi-gegevens (WiFi staat al in STA-stand)
static void plat_wifi_erase_credentials() {
#if BOARD_CYD
  WiFi.disconnect(false, false);
  WiFi.eraseAP();
#else
  WiFi.persistent(true);
  WiFi.disconnect(false, true);
  delay(100);
  WiFi.persistent(false);
#endif
}

// Voor de captive portal: zorgen dat WiFiManager de gegevens in flash bewaart
static void plat_portal_prepare() {
#if BOARD_CYD
  WiFi.mode(WIFI_OFF);                   // driver opnieuw starten met opslag in flash,
  WiFi.persistent(true);                 // anders bewaart de portal de WiFi-gegevens alleen in RAM
#endif
}
