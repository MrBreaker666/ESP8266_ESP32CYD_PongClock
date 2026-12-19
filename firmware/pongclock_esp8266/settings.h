// Instellingen in EEPROM. De WiFi-gegevens zelf bewaart de ESP8266 apart in flash.
#pragma once
#include <EEPROM.h>

// keuzes op het startscherm
#define BOOT_NONE    0
#define BOOT_SETUP   1   // A
#define BOOT_WIFI    2   // B
#define BOOT_FACTORY 3   // A + B (gelijk aan BOOT_SETUP | BOOT_WIFI)

static void show_text(const char *a, const char *b);   // in timesync.ino

struct Settings {
  uint32_t magic;
  uint8_t  ampm;          // 0 = 24 uur, 1 = 12 uur
  uint8_t  brightness;    // 0..15
  char     tz[48];        // tijdzone (POSIX TZ-tekst)
  char     ntp[64];       // NTP-server
  char     portalPw[64];  // wachtwoord van het setup-netwerk, leeg = nog niet gekozen
  uint8_t  mode;          // gekozen klokmodus (0..6)
  uint8_t  randomOn;      // 1 = random-stand aan
  uint32_t checksum;
};

// mode en randomOn staan op plekken die in v11 opvulbytes (altijd 0) waren: de opslag van v11
// blijft daardoor geldig, met modus Normaal en random uit.
static_assert(sizeof(Settings) == 188 && offsetof(Settings, mode) == 182 && offsetof(Settings, checksum) == 184,
              "opslagindeling gewijzigd: instellingen van v11 gaan verloren");

static const uint32_t SETTINGS_MAGIC = 0x504F4E47UL;  // "PONG"
static Settings cfg;      // globaal: SNTP houdt een verwijzing naar cfg.ntp vast

// ---- Nieuw in v12: apart blok achter de oude instellingen, zodat die geldig blijven ----
#define EVENT_COUNT 20
#define EVENT_TEXT  36

struct Event {
  uint8_t day, month;              // 0 = leeg
  char    text[EVENT_TEXT + 1];
};

struct Extra {
  uint32_t magic;
  uint8_t  sleepOn;                // slaapstand aan
  uint8_t  sleepDim;               // soort: 0 = scherm uit, 1 = gedimd, 2 = klok klein
  uint8_t  dimLevel;               // helderheid bij dimmen (0..15)
  uint8_t  sleepNotify;            // meldingen tonen tijdens slaapstand
  uint16_t sleepStart, sleepEnd;   // minuten na middernacht
  uint8_t  eventsEvery;            // speciale dagen elke zoveel minuten (0 = uit)
  uint8_t  notifyStyle;            // meldingsstijl (0..3); in v12 altijd 0
  uint16_t mqttPort;
  char     mqttHost[64];           // leeg = MQTT uit
  char     mqttUser[33];
  char     mqttPass[65];
  Event    events[EVENT_COUNT];
  uint8_t  iconStill;              // icoontjes bewegen: zie ICON_MOVE_*; tot v14.5 opvulbyte (altijd 0)
  uint8_t  pongBlink;              // 1 = Pong knippert op score; tot v14.8 opvulbyte (altijd 0)
  uint8_t  autoDate;               // 1 = datum automatisch tonen (om de 10-15 min); nieuw in v15.16
  uint8_t  _pad1;                  // was randomHours (1..24) in v15.18; nu alleen migratie
  uint16_t randomMins;             // random-interval in minuten (1..1440); nieuw in v15.19
  uint16_t randomMask;             // bit i = modus i mag in random (0..9); nieuw in v15.21
  uint8_t  nyOff;                  // 1 = nieuwjaarsmelding uit (0 = aan); nieuw in v15.38
  uint8_t  randomHi;               // bit 0/1 = modus 16 (Tetris) / 17 (Analoog) in random; bits voor modi 0..15 staan in randomMask
  uint32_t checksum;
};

// t/m v15.15: sizeof 964. v15.16-20: sizeof 968 (checksum @964).
// v15.21: randomMask erbij; sizeof 972 (checksum @968).
static_assert(offsetof(Extra, iconStill) == 958 && offsetof(Extra, pongBlink) == 959 &&
              offsetof(Extra, autoDate) == 960 && offsetof(Extra, randomMins) == 962 &&
              offsetof(Extra, randomMask) == 964 && offsetof(Extra, checksum) == 968 &&
              sizeof(Extra) == 972,
              "opslagindeling gewijzigd: instellingen gaan verloren");
static const uint32_t EXTRA_MAGIC = 0x504E4732UL;     // "PNG2"
static Extra ex;
// random-masker: 18 bits (modi 0..17); laag deel in randomMask, bit 16 en 17 in randomHi
#define RANDOM_MASK_ALL 0x3FFFFUL
#define RANDOM_MASK_DEFAULT 0x3FFUL
static inline uint32_t rmask_get() { return ((uint32_t)(ex.randomHi & 3) << 16) | ex.randomMask; }
static inline void rmask_set(uint32_t m) { ex.randomMask = (uint16_t)(m & 0xFFFF); ex.randomHi = (uint8_t)((m >> 16) & 3); }
#define EXTRA_ADDR   (sizeof(Settings))

// ---- Nieuw in v13: de naam in een eigen blok, zodat de instellingen van v12 geldig blijven ----
struct NameBlock {
  uint32_t magic;
  char     name[NAME_MAX + 4];     // leeg = DEFAULT_NAME
  uint32_t checksum;
};
static const uint32_t NAME_MAGIC = 0x504E4733UL;      // "PNG3"
static NameBlock nm;
#define NAME_ADDR    (sizeof(Settings) + sizeof(Extra))

// ---- Nieuw in v15.32/v15.33: de waarden van de MQTT-modus (topic, prefix, suffix) in een eigen blok ----
struct ValSlot {
  char    topic[64];               // MQTT-topic waarop de klok luistert (leeg = niet gebruikt)
  char    pre[8];                  // prefix: label links van de klok (max 7 tekens)
  char    post[8];                 // suffix: achter de waarde (max 7 tekens)
  char    key[16];                 // optioneel: sleutel als de payload JSON is
  uint8_t dec;                     // 0..3 decimalen, 4 = zoals ontvangen
};
struct ValBlock {
  uint32_t magic;
  uint8_t  style;                  // 0 = klein (twee regels), 1 = scrollend
  uint8_t  speed;                  // scrolsnelheid in pixels per seconde (3..30)
  uint8_t  flags;                  // bit 0..3: waarde aan, bit 4: willekeurige volgorde, bit 7: ingesteld
  uint8_t  every;                  // seconden tussen twee waarden (2..255)
  ValSlot  s[4];
  uint32_t checksum;
};
// v15.32 had een kleiner blok; wordt bij het laden omgezet
struct OldValSlot { char topic[64]; char pre[6]; char post[6]; char key[16]; uint8_t dec; };
struct OldValBlock { uint32_t magic; OldValSlot s[4]; uint32_t checksum; };
static const uint32_t VAL_MAGIC_OLD = 0x50564C31UL;   // "PVL1"
static const uint32_t VAL_MAGIC = 0x50564C32UL;       // "PVL2"
#define VB_ON(i)    (1 << (i))
#define VB_RANDOM   0x10
#define VB_INIT     0x80
static ValBlock vb;
// Weer-modus (v15.39): bron 0 = Home Assistant/MQTT-topics, 1 = internet (wttr.in)
struct WxBlock {
  uint32_t magic;
  uint8_t  source;
  uint8_t  _p[3];                  // _p[0]: lijst rond de klok op de CYD (FRAME_*), tot v15.57 altijd 0
                                   // _p[1]: bit 0 = digitale klok in de modus Analoog (v15.97), tot dan altijd 0
  char     place[32];              // plaats voor de internetbron (naam of "breedte,lengte")
  char     tempTopic[64];          // MQTT: topic met de temperatuur
  char     condTopic[64];          // MQTT: topic met de weertoestand (bijv. rainy)
  char     tempKey[16];            // MQTT: JSON-sleutel van de temperatuur (optioneel)
  uint32_t checksum;
};
static const uint32_t WX_MAGIC = 0x50575831UL;        // "PWX1"
static WxBlock wx;
static const char *const WX_SOURCE_NAMES[2] = { "Home Assistant", "Internet" };
#define VAL_ADDR     (NAME_ADDR + sizeof(NameBlock))
#define WX_ADDR      (VAL_ADDR + sizeof(ValBlock))
#if BOARD_CYD
// CYD (v15.63): tekst boven de klok in een eigen blok achter de rest
#define TITLE_MAX 20
struct CydBlock {
  uint32_t magic;
  char     title[TITLE_MAX + 4];   // leeg = geen tekst
  uint8_t  ledColor;               // LED-kleur (0 = amber), nieuw in v15.66
  uint8_t  touchAct[2];            // v15.83: actie per gebaar, 4 bits elk (gebaar 0 en 1, 2 en 3)
  uint8_t  touchSet;               // bit 0: touchAct is ingesteld (anders TOUCH_ACT_DEFAULT); was 0
  uint32_t checksum;
};
struct CydBlockV1 { uint32_t magic; char title[TITLE_MAX + 4]; uint32_t checksum; };   // v15.63-v15.65
static const uint32_t CYD_MAGIC_V1 = 0x50435931UL;    // "PCY1"
static const uint32_t CYD_MAGIC = 0x50435932UL;       // "PCY2"
static CydBlock cy;
#define CYD_ADDR     (WX_ADDR + sizeof(WxBlock))
#define EEPROM_BYTES (CYD_ADDR + sizeof(CydBlock))
static void cyd_defaults() {
  memset(&cy, 0, sizeof(cy));
  cy.magic = CYD_MAGIC;
  strcpy(cy.title, "Retro Games Clock");   // v15.95, was "Pong"
}
#else
#define EEPROM_BYTES (WX_ADDR + sizeof(WxBlock))
#endif
static void wx_defaults() {
  memset(&wx, 0, sizeof(wx));
  wx.magic = WX_MAGIC;
  wx.source = 1;
  strcpy(wx.place, "Amsterdam");
}
static void val_defaults() {
  memset(&vb, 0, sizeof(vb));
  vb.magic = VAL_MAGIC;
  vb.speed = 8;
  vb.flags = VB_INIT | 0x0F;           // alle waarden aan, vaste volgorde
  vb.every = 4;
  for (int i = 0; i < 4; i++) vb.s[i].dec = 1;
}
static_assert(EEPROM_BYTES <= 4096, "instellingen passen niet in de EEPROM-sector");

static uint32_t fnv(const void *data, size_t len) {
  const uint8_t *p = (const uint8_t *)data;
  uint32_t sum = 2166136261UL;
  for (size_t i = 0; i < len; i++) { sum ^= p[i]; sum *= 16777619UL; }
  return sum;
}

static uint32_t settings_checksum(const Settings &s) { return fnv(&s, offsetof(Settings, checksum)); }

static void event_set(int i, uint8_t day, uint8_t month, const char *text) {
  ex.events[i].day = day;
  ex.events[i].month = month;
  strlcpy(ex.events[i].text, text, sizeof(ex.events[i].text));
}

static void extra_defaults() {
  memset(&ex, 0, sizeof(ex));
  ex.magic = EXTRA_MAGIC;
  ex.dimLevel = 0;
  ex.sleepNotify = 1;
  ex.sleepStart = 23 * 60;
  ex.sleepEnd = 7 * 60;
  ex.eventsEvery = 15;
  ex.mqttPort = 1883;
  ex.autoDate = 1;                 // standaard aan, zoals vóór deze optie
  ex.randomMins = 180;             // 3 uur, ongeveer zoals de oude vaste 2-4 uur
  ex.randomMask = 0x3FF;           // alle 10 modi (0..9)
  event_set(0, 1, 1, "Gelukkig nieuwjaar!");
  event_set(1, 25, 12, "Fijne kerstdagen");
}

static void settings_defaults() {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = SETTINGS_MAGIC;
  cfg.ampm = 0;
  cfg.brightness = 15;
  strlcpy(cfg.tz, DEFAULT_TZ, sizeof(cfg.tz));
  strlcpy(cfg.ntp, DEFAULT_NTP, sizeof(cfg.ntp));
}

static void name_defaults() {
  memset(&nm, 0, sizeof(nm));
  nm.magic = NAME_MAGIC;
}

static const char *clock_name() { return nm.name[0] ? nm.name : DEFAULT_NAME; }

static void defaults_all() {
  settings_defaults(); extra_defaults(); name_defaults(); val_defaults(); wx_defaults();
#if BOARD_CYD
  cyd_defaults();
#endif
}

static void settings_save() {
  cfg.checksum = settings_checksum(cfg);
  ex.checksum = fnv(&ex, offsetof(Extra, checksum));
  EEPROM.put(0, cfg);
  EEPROM.put(EXTRA_ADDR, ex);
  nm.checksum = fnv(&nm, offsetof(NameBlock, checksum));
  EEPROM.put(NAME_ADDR, nm);
  vb.checksum = fnv(&vb, offsetof(ValBlock, checksum));
  EEPROM.put(VAL_ADDR, vb);
  wx.checksum = fnv(&wx, offsetof(WxBlock, checksum));
  EEPROM.put(WX_ADDR, wx);
#if BOARD_CYD
  cy.checksum = fnv(&cy, offsetof(CydBlock, checksum));
  EEPROM.put(CYD_ADDR, cy);
#endif
  if (!EEPROM.commit()) Serial.println("EEPROM opslaan mislukt");   // schrijft alleen bij wijzigingen
}

static void settings_load() {
  EEPROM.begin(EEPROM_BYTES);
  EEPROM.get(0, cfg);
  if (cfg.magic != SETTINGS_MAGIC || cfg.checksum != settings_checksum(cfg)) {
    Serial.println("Geen geldige instellingen: standaardwaarden");
    settings_defaults();
  }
  if (cfg.mode > 17) cfg.mode = 0;          // 17 = Analoog (NUM_DISPLAY_MODES)
  if (cfg.randomOn > 1) cfg.randomOn = 0;
  cfg.tz[sizeof(cfg.tz) - 1] = cfg.ntp[sizeof(cfg.ntp) - 1] = cfg.portalPw[sizeof(cfg.portalPw) - 1] = 0;

  EEPROM.get(EXTRA_ADDR, ex);
  if (ex.magic == EXTRA_MAGIC && ex.checksum == fnv(&ex, offsetof(Extra, checksum))) {
    EEPROM.get(NAME_ADDR, nm);
    if (nm.magic != NAME_MAGIC || nm.checksum != fnv(&nm, offsetof(NameBlock, checksum))) name_defaults();
    nm.name[NAME_MAX] = 0;
  } else {
    // Probe v15.16–v15.20 layout (sizeof 968, checksum @964)
    uint8_t raw968[968];
    for (size_t i = 0; i < sizeof(raw968); i++) raw968[i] = EEPROM.read(EXTRA_ADDR + i);
    uint32_t magic968, cs968;
    memcpy(&magic968, raw968, 4);
    memcpy(&cs968, raw968 + 964, 4);
    if (magic968 == EXTRA_MAGIC && cs968 == fnv(raw968, 964)) {
      Serial.println("Instellingen → v15.21 (random-masker alle modi)");
      memset(&ex, 0, sizeof(ex));
      memcpy(&ex, raw968, 964);       // t/m randomMins
      ex.randomMask = 0x3FF;
      EEPROM.get(sizeof(Settings) + 968, nm);
      if (nm.magic != NAME_MAGIC || nm.checksum != fnv(&nm, offsetof(NameBlock, checksum))) name_defaults();
      nm.name[NAME_MAX] = 0;
      settings_save();
    } else {
      // Probe t/m v15.15 (sizeof 964, checksum @960)
      uint8_t raw964[964];
      for (size_t i = 0; i < sizeof(raw964); i++) raw964[i] = EEPROM.read(EXTRA_ADDR + i);
      uint32_t magic964, cs964;
      memcpy(&magic964, raw964, 4);
      memcpy(&cs964, raw964 + 960, 4);
      if (magic964 == EXTRA_MAGIC && cs964 == fnv(raw964, 960)) {
        Serial.println("Instellingen v15.15 → v15.21");
        memset(&ex, 0, sizeof(ex));
        memcpy(&ex, raw964, 960);
        ex.autoDate = 1;
        ex.randomMins = 180;
        ex.randomMask = 0x3FF;
        EEPROM.get(sizeof(Settings) + 964, nm);
        if (nm.magic != NAME_MAGIC || nm.checksum != fnv(&nm, offsetof(NameBlock, checksum))) name_defaults();
        nm.name[NAME_MAX] = 0;
        settings_save();
      } else {
        Serial.println("Nieuwe v12-instellingen: standaardwaarden");
        extra_defaults();
        EEPROM.get(NAME_ADDR, nm);
        if (nm.magic != NAME_MAGIC || nm.checksum != fnv(&nm, offsetof(NameBlock, checksum))) name_defaults();
        nm.name[NAME_MAX] = 0;
      }
    }
  }
  EEPROM.get(WX_ADDR, wx);
  if (wx.magic != WX_MAGIC || wx.checksum != fnv(&wx, offsetof(WxBlock, checksum))) wx_defaults();
  wx.place[sizeof(wx.place) - 1] = wx.tempTopic[sizeof(wx.tempTopic) - 1] = 0;
  wx.condTopic[sizeof(wx.condTopic) - 1] = wx.tempKey[sizeof(wx.tempKey) - 1] = 0;
  if (wx.source > 1) wx.source = 1;
  wx._p[1] &= 1;                       // alleen bit 0 (digitale klok bij Analoog) bestaat
#if BOARD_CYD
  EEPROM.get(CYD_ADDR, cy);
  if (cy.magic != CYD_MAGIC || cy.checksum != fnv(&cy, offsetof(CydBlock, checksum))) {
    CydBlockV1 o;
    EEPROM.get(CYD_ADDR, o);
    cyd_defaults();
    if (o.magic == CYD_MAGIC_V1 && o.checksum == fnv(&o, offsetof(CydBlockV1, checksum)))
      memcpy(cy.title, o.title, sizeof(cy.title));      // tekst van v15.63 bewaren
  }
  cy.title[TITLE_MAX] = 0;
  if (cy.ledColor >= LED_COLOR_COUNT) cy.ledColor = 0;
#endif
  EEPROM.get(VAL_ADDR, vb);
  if (vb.magic != VAL_MAGIC || vb.checksum != fnv(&vb, offsetof(ValBlock, checksum))) {
    OldValBlock ob;
    EEPROM.get(VAL_ADDR, ob);
    val_defaults();
    if (ob.magic == VAL_MAGIC_OLD && ob.checksum == fnv(&ob, offsetof(OldValBlock, checksum))) {   // van v15.32
      for (int i = 0; i < 4; i++) {
        memcpy(vb.s[i].topic, ob.s[i].topic, sizeof(ob.s[i].topic));
        memcpy(vb.s[i].pre, ob.s[i].pre, sizeof(ob.s[i].pre));
        memcpy(vb.s[i].post, ob.s[i].post, sizeof(ob.s[i].post));
        memcpy(vb.s[i].key, ob.s[i].key, sizeof(ob.s[i].key));
        vb.s[i].dec = ob.s[i].dec;
      }
    }
  }
  for (int i = 0; i < 4; i++) {
    vb.s[i].topic[sizeof(vb.s[i].topic) - 1] = vb.s[i].pre[sizeof(vb.s[i].pre) - 1] = 0;
    vb.s[i].post[sizeof(vb.s[i].post) - 1] = vb.s[i].key[sizeof(vb.s[i].key) - 1] = 0;
    if (vb.s[i].dec > 4) vb.s[i].dec = 1;
  }
  if (vb.style > 1) vb.style = 0;
  if (vb.speed < 3 || vb.speed > 30) vb.speed = 8;
  if (!(vb.flags & VB_INIT)) { vb.flags = VB_INIT | 0x0F; vb.every = 4; }    // blok van v15.32/v15.33: alles aan
  if (vb.every < 2) vb.every = 4;
  if (ex.notifyStyle >= NOTIFY_STYLES) ex.notifyStyle = 0;
  if (ex.iconStill >= ICON_MOVE_CHOICES) ex.iconStill = ICON_MOVE_DAY;
  if (ex.pongBlink > 1) ex.pongBlink = 0;
  if (ex.autoDate > 1) ex.autoDate = 1;
  if (ex.nyOff > 1) ex.nyOff = 0;
  // v15.18 bewaarde uren in _pad1; omzetten naar minuten als randomMins nog leeg/ongeldig is
  if (ex.randomMins < 1 || ex.randomMins > 1440) {
    if (ex._pad1 >= 1 && ex._pad1 <= 24) ex.randomMins = (uint16_t)ex._pad1 * 60;
    else ex.randomMins = 180;
  }
  ex.randomHi &= 3;
  if (rmask_get() == 0) rmask_set(RANDOM_MASK_DEFAULT);
}
