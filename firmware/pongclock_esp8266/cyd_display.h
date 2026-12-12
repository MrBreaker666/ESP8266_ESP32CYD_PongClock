// CYD: scherm en touch. Wordt alleen voor de ESP32 (CYD) gebruikt; zie pongclock_esp8266.ino.
// Wordt midden in pongclock_esp8266.ino ingevoegd (gebruikt de globale waarden van daar).

// ****** CYD: virtueel LED-paneel op het TFT-scherm ******
// De rest van de firmware denkt nog steeds dat er twee HT1632C-chips zijn (48x16 LED's). Wat voorheen
// via ht1632_senddata() naar een chip ging, tekenen we hier als ronde "LED's" op het 320x240 scherm.
// ht1632_shadowram[] (verderop) blijft het beeldgeheugen; cyd_shown[] onthoudt wat er nu op het
// scherm staat, zodat we alleen LED's tekenen die echt veranderen.

static TFT_eSPI tft;
static SPIClass touchSpi(VSPI);
static XPT2046_Touchscreen touchPanel(TOUCH_CS, TOUCH_IRQ);
static byte cyd_shown[NUM_DISPLAYS * 96];   // per adres: welke 4 LED's nu op het scherm aan staan
static bool cyd_leds_on = true;             // HT1632_CMD_LEDON / LEDOFF
static byte cyd_pwm = 15;                   // laatst gekozen helderheid 0-15

// kleuren per kolom (bij "Regenboog" verschilt elke kolom), berekend door cyd_make_colors()
static uint16_t cyd_on[48], cyd_off[48];
static uint16_t cyd_accent = 0xFC00;       // hoofdkleur, voor lijst en tekst
static bool hdActive = false;              // Home Assistant-scherm open: de klok tekent dan niet (zie hadash.ino)

static void cyd_rgb_hue(int h, uint8_t &r, uint8_t &g, uint8_t &b) {   // h = 0..359, volle verzadiging
  int x = (h % 60) * 255 / 60;
  switch (h / 60) {
    case 0: r = 255; g = x; b = 0; break;
    case 1: r = 255 - x; g = 255; b = 0; break;
    case 2: r = 0; g = 255; b = x; break;
    case 3: r = 0; g = 255 - x; b = 255; break;
    case 4: r = x; g = 0; b = 255; break;
    default: r = 255; g = 0; b = 255 - x; break;
  }
}

static void cyd_make_colors(byte choice) {
  static const uint8_t RGB[LED_COLOR_COUNT - 1][3] = {
    {255, 128,   0},   // amber
    {255,  16,   0},   // rood
    {110, 255,  10},   // groen (geelgroen, zoals de LED's van de Sure 2416)
    {255, 200, 130},   // warm wit
    {130, 205, 255},   // ijsblauw
    {  0, 255, 220},   // cyaan
    {190,  60, 255},   // paars
    {255,  70, 160},   // roze
    {255, 190,   0},   // goud
  };
  for (byte x = 0; x < 48; x++) {
    uint8_t r, g, b;
    if (choice == LED_COLOR_COUNT - 1) cyd_rgb_hue(x * 300 / 47, r, g, b);   // regenboog: rood links, paars rechts
    else { r = RGB[choice][0]; g = RGB[choice][1]; b = RGB[choice][2]; }
    cyd_on[x] = tft.color565(r, g, b);
    cyd_off[x] = tft.color565(r * LED_OFF_LEVEL / 256, g * LED_OFF_LEVEL / 256, b * LED_OFF_LEVEL / 256);
  }
  cyd_accent = (choice == LED_COLOR_COUNT - 1) ? tft.color565(255, 255, 255) : cyd_on[24];
}

static inline int cyd_px(byte x) { return LED_X0 + x * LED_PITCH; }
static inline int cyd_py(byte y) { return LED_Y0 + y * LED_PITCH; }

static void cyd_draw_led(byte x, byte y, bool on) {
  uint16_t c = on ? cyd_on[x] : cyd_off[x];
  if (LED_RADIUS > 0) tft.fillCircle(cyd_px(x), cyd_py(y), LED_RADIUS, c);
  else tft.fillRect(cyd_px(x) - LED_PITCH / 2 + 1, cyd_py(y) - LED_PITCH / 2 + 1, LED_PITCH - 1, LED_PITCH - 1, c);
}

// Achtergrondverlichting: HT1632-helderheid 0-15 -> PWM. 0 is bij de HT1632C nog zwak zichtbaar, hier ook.
static void cyd_backlight() {
  uint32_t duty = 0;
  if (cyd_leds_on) duty = BL_MIN + ((uint32_t)(cyd_pwm + 1) * (cyd_pwm + 1) * (255 - BL_MIN)) / 256;
  if (hdActive) duty = HD_BACKLIGHT;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(TFT_BL, duty);
#else
  ledcWrite(BL_PWM_CHANNEL, duty);
#endif
}

// vervangt de bit-bang aansturing van de HT1632C: alleen helderheid en aan/uit doen er nog toe
static void ht1632_sendcmd (byte d, byte command)
{
  if (d != 0) return;                       // de firmware stuurt elk commando naar beide chips
  if ((command & 0xF0) == HT1632_CMD_PWM) { cyd_pwm = command & 0x0F; cyd_backlight(); }
  else if (command == HT1632_CMD_LEDOFF)  { cyd_leds_on = false; cyd_backlight(); }
  else if (command == HT1632_CMD_LEDON)   { if (!cyd_leds_on) { cyd_leds_on = true; cyd_backlight(); } }
}

// "schrijf 4 bits naar chip d op adres address": teken de LED's die anders zijn dan op het scherm
static void ht1632_senddata (byte d, byte address, byte data)
{
  if (address >= 96 || hdActive) return;    // Home Assistant-scherm open: na sluiten tekent keepalive het bij
  byte i = d * 96 + address;
  byte diff = (cyd_shown[i] ^ data) & 0x0F;
  if (!diff) return;
  byte x = d * 24 + (address >> 2);
  byte y0 = (address & 3) * 4;
  for (byte k = 0; k < 4; k++) {
    byte bit = 8 >> k;                      // zelfde bitvolgorde als ht1632_plot()
    if (diff & bit) cyd_draw_led(x, y0 + k, data & bit);
  }
  cyd_shown[i] = data & 0x0F;
}

// ---- lijst rond de klok ----
// Binnenrand: net buiten de buitenste LED's. Daarbuiten tekenen we de lijst.
#define FR_X  (LED_X0 - LED_PITCH / 2 - 2)
#define FR_Y  (LED_Y0 - LED_PITCH / 2 - 2)
#define FR_W  (48 * LED_PITCH + 4)
#define FR_H  (16 * LED_PITCH + 4)
static byte cyd_frame = 0;

static uint16_t cyd_mix(uint8_t r1, uint8_t g1, uint8_t b1, uint8_t r2, uint8_t g2, uint8_t b2, int i, int n) {
  int r = r1 + (r2 - r1) * i / n, g = g1 + (g2 - g1) * i / n, b = b1 + (b2 - b1) * i / n;
  return tft.color565(r, g, b);
}

// ring op afstand d buiten de binnenrand
static void cyd_ring(int d, uint16_t c) {
  tft.drawRoundRect(FR_X - d, FR_Y - d, FR_W + 2 * d, FR_H + 2 * d, 4 + d, c);
}

static void cyd_draw_frame(byte style) {
  switch (style) {
    case 1:                                            // dunne lijn
      cyd_ring(4, cyd_accent);
      break;
    case 2:                                            // dubbele lijn
      cyd_ring(3, cyd_accent); cyd_ring(4, cyd_accent);
      cyd_ring(9, cyd_accent);
      break;
    case 3:                                            // hout: donker binnen, licht midden, donker buiten
      for (int i = 0; i < 16; i++) {
        int t = i < 8 ? i : 15 - i;
        cyd_ring(i + 1, cyd_mix(60, 30, 10, 150, 90, 40, t, 7));
      }
      cyd_ring(17, tft.color565(30, 15, 5));
      break;
    case 4:                                            // metaal: verloop van donker naar licht
      for (int i = 0; i < 12; i++) cyd_ring(i + 1, cyd_mix(200, 200, 210, 70, 70, 80, i, 11));
      cyd_ring(13, tft.color565(30, 30, 35));
      break;
    case 5: {                                          // groene printplaat met 4 schroefjes
      uint16_t pcb = tft.color565(10, 45, 20);
      tft.fillRoundRect(FR_X - 14, FR_Y - 14, FR_W + 28, FR_H + 28, 6, pcb);
      uint16_t s = tft.color565(170, 170, 170);
      int xs[2] = { FR_X - 8, FR_X + FR_W + 7 }, ys[2] = { FR_Y - 8, FR_Y + FR_H + 7 };
      for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) {
        tft.fillCircle(xs[a], ys[b], 3, s);
        tft.drawFastHLine(xs[a] - 2, ys[b], 5, pcb);
      }
      break;
    }
    default: break;                                    // geen lijst
  }
}

// Bovenkant van de lijst (buitenste rij pixels) per stijl, om de tekst erboven te centreren
static int cyd_frame_top(byte style) {
  switch (style) {
    case 1: return FR_Y - 4;
    case 2: return FR_Y - 9;
    case 3: return FR_Y - 17;
    case 4: return FR_Y - 13;
    case 5: return FR_Y - 14;
    default: return FR_Y;
  }
}

// Eigen tekst (webinterface, standaard "Pong") midden in de lege ruimte boven de lijst
static void cyd_draw_title() {
  const char *t = cy.title;
  if (!t[0]) return;
  int space = cyd_frame_top(cyd_frame) - 2;        // vrije hoogte: van y = 0 tot net boven de lijst
  int len = strlen(t);
  int size = (len * 18 <= 300 && space >= 30) ? 3 : 2;   // groot (18 px per teken) als het past
  tft.setTextFont(1);
  tft.setTextSize(size);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(cyd_accent, SCREEN_BG);
  tft.drawString(t, 160, space / 2 + 1);
}

// hele scherm opnieuw: achtergrond, lijst en alle LED's zoals ze nu staan
static void cyd_redraw_all() {
  tft.fillScreen(SCREEN_BG);
  cyd_draw_frame(cyd_frame);
  cyd_draw_title();
  for (byte i = 0; i < NUM_DISPLAYS * 96; i++) {
    byte x = (i / 96) * 24 + ((i % 96) >> 2), y0 = (i & 3) * 4;
    for (byte k = 0; k < 4; k++) cyd_draw_led(x, y0 + k, cyd_shown[i] & (8 >> k));
  }
}

void cyd_set_title() { cyd_redraw_all(); }

void cyd_set_color(byte choice) {
  cyd_make_colors(choice < LED_COLOR_COUNT ? choice : 0);
  cyd_redraw_all();
}

void cyd_set_frame(byte style) {
  if (style >= FRAME_COUNT) style = 0;
  cyd_frame = style;
  cyd_redraw_all();
}

// scherm, achtergrondverlichting en touch starten
void ht1632_setup()
{
  // RGB-LED op de achterkant uit (actief laag)
  pinMode(PIN_RGB_R, OUTPUT); digitalWrite(PIN_RGB_R, HIGH);
  pinMode(PIN_RGB_G, OUTPUT); digitalWrite(PIN_RGB_G, HIGH);
  pinMode(PIN_RGB_B, OUTPUT); digitalWrite(PIN_RGB_B, HIGH);

  tft.init();
  tft.setRotation(DISPLAY_ROTATION);
  tft.fillScreen(SCREEN_BG);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(TFT_BL, 5000, 8);
#else
  ledcSetup(BL_PWM_CHANNEL, 5000, 8);
  ledcAttachPin(TFT_BL, BL_PWM_CHANNEL);
#endif
  cyd_backlight();
  memset(cyd_shown, 0, sizeof(cyd_shown));
  cyd_make_colors(cy.ledColor);             // LED-kleur uit de instellingen
  cyd_set_frame(wx._p[0]);                  // lijst uit de instellingen (settings_load() was al)

  touchSpi.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  touchPanel.begin(touchSpi);
  touchPanel.setRotation(DISPLAY_ROTATION);
  pinMode(PIN_BOOT_BTN, INPUT_PULLUP);
}

// Kalibratie van de touch (v15.84): de ruwe XPT2046-waarde bij de linker- en rechterrand (tcX0, tcX1) en de
// boven- en onderrand (tcY0, tcY1) van het scherm. Zonder kalibratie de waarden uit config.h. Gemeten met het
// kalibratiescherm (tc_run() in hadash.ino, te starten via de webpagina of Home Assistant), bewaard in LittleFS.
static int16_t tcX0 = TOUCH_SWAP_LR ? HD_TOUCH_X_MAX : HD_TOUCH_X_MIN, tcX1 = TOUCH_SWAP_LR ? HD_TOUCH_X_MIN : HD_TOUCH_X_MAX;
static int16_t tcY0 = HD_TOUCH_FLIP_Y ? HD_TOUCH_Y_MAX : HD_TOUCH_Y_MIN, tcY1 = HD_TOUCH_FLIP_Y ? HD_TOUCH_Y_MIN : HD_TOUCH_Y_MAX;
static bool tcCal = false;                  // gekalibreerd (anders links/rechts met TOUCH_SPLIT_X, zoals vroeger)
static bool touchCalReq = false;            // hd_service() opent het kalibratiescherm
static int tc_x(int raw) { return constrain((long)(raw - tcX0) * 320 / (tcX1 - tcX0), 0, 319); }   // schermpixel
static int tc_y(int raw) { return constrain((long)(raw - tcY0) * 240 / (tcY1 - tcY0), 0, 239); }

// Touch ruw uitlezen: 0 = niet aangeraakt, 1 = linkerhelft (knop A), 2 = rechterhelft (knop B).
static byte touch_read() {
  if (!touchPanel.touched()) return 0;
  TS_Point p = touchPanel.getPoint();
  if (p.z < TOUCH_MIN_Z) return 0;
  if (tcCal) return tc_x(p.x) < 160 ? 1 : 2;
  bool left = p.x < TOUCH_SPLIT_X;
  if (TOUCH_SWAP_LR) left = !left;
  return left ? 1 : 2;
}

// Gebaren buiten de menu's (v15.83): tik links, tik rechts, dubbele tik en vasthouden (TOUCH_LONG_MS, waar dan
// ook op het scherm) krijgen elk een actie uit de instellingen (touch_act(), standaard knop A, knop B, timer
// stoppen en het Home Assistant-scherm). Zodat een lange aanraking niet ook als tik telt, meldt touch_side()
// een korte tik pas bij het loslaten (TOUCH_TAP_MS lang), en als de dubbele tik een actie heeft pas als er
// binnen TOUCH_DOUBLE_MS geen tweede tik komt. In het instellingenmenu en het modusmenu (TouchDirect, zie
// pongclock_esp8266.ino) werkt de touch zoals vroeger: meteen, links = A, rechts = B, en vasthouden telt door.
byte touch_act(byte g);                     // extras.ino
static bool touchLongOk = false;            // na het opstarten aan (hd_ready())
static byte touchDirect = 0;                // > 0: in een menu, geen lang aanraken
static bool touchLongReq = false;           // hd_service() opent het Home Assistant-scherm
static bool touchStopReq = false;           // hd_service() stopt de timer
static bool touchStopShow = false;          // timer_run() toont dan even "STOP"
struct TouchDirectGuard {                   // zolang deze bestaat: touch meteen doorgeven (menu's)
  TouchDirectGuard() { touchDirect++; }
  ~TouchDirectGuard() { touchDirect--; }
};
#define TOUCH_DIRECT() TouchDirectGuard touchDirectGuard

// Touch bijhouden. Wordt aangeroepen door de knoppen (reader = true) en ook gewoon tussendoor, vanuit
// get_time() en tijdens elke delay() (reader = false, zie cyd_delay()), zodat lang aanraken overal werkt,
// ook als de klok even niet naar de knoppen kijkt (datum, animaties). Hooguit elke 10 ms echt uitlezen.
// Een korte tik blijft staan tot een knop hem leest (dan nog TOUCH_TAP_MS), maar hooguit TOUCH_TAP_KEEP_MS.
static byte touch_update(bool reader) {
  static unsigned long last = 0, t0 = 0, seen = 0, pulseEnd = 0, pulseAt = 0, tapAt = 0;
  static byte side = 0, downSide = 0, pulseSide = 0, tapSide = 0;
  static bool longDone = false, wasDirect = true;
  unsigned long now = millis();
  auto act = [&](byte a) {                                   // een actie uitvoeren (TACT_*)
    if (a == TACT_A || a == TACT_B) { pulseSide = a == TACT_A ? 1 : 2; pulseEnd = 0; pulseAt = now; }
    else if (a == TACT_HA) touchLongReq = true;
    else if (a == TACT_TIMER_STOP) touchStopReq = true;
  };
  bool direct = !touchLongOk || touchDirect || hdActive;
  if (now - last >= 10) {
    last = now;
    byte raw = touch_read();
    if (direct) {                                            // zoals vroeger: meteen doorgeven
      wasDirect = true;
      pulseSide = 0;
      if (raw && raw != downSide) { t0 = now; longDone = false; }
      // in een menu: links (knop A) TOUCH_LONG_DIRECT_MS vasthouden = Home Assistant
      if (raw == 1 && touchLongOk && !hdActive && !longDone && now - t0 >= TOUCH_LONG_DIRECT_MS) {
        longDone = true; touchLongReq = true;
      }
      if (!raw && now - seen >= 60) downSide = 0;
      if (raw) { downSide = raw; seen = now; }
      side = raw;
    } else {
      if (wasDirect) {
        wasDirect = false;
        tapSide = 0;
        if (downSide) longDone = true;                       // wie nog vasthoudt na een menu: niets doen
        touchLongReq = touchLongReq && longDone;
      }
      if (raw) seen = now;
      bool down = raw || (downSide && now - seen < 60);      // de touch valt soms even weg
      // een eerste tik waar geen tweede op volgde: nu als enkele tik tellen
      if (tapSide && !downSide && now - tapAt > TOUCH_DOUBLE_MS) { act(touch_act(tapSide - 1)); tapSide = 0; }
      if (downSide) {
        if (down) {
          if (!longDone && now - t0 >= TOUCH_LONG_MS) {      // vasthouden (een tik ervoor vervalt)
            longDone = true; tapSide = 0;
            act(touch_act(3));
          }
        } else {
          if (!longDone) {                                   // korte tik, bij het loslaten
            if (tapSide) { tapSide = 0; act(touch_act(2)); }                  // tweede tik: dubbele tik
            else if (touch_act(2) == TACT_NONE) act(touch_act(downSide - 1)); // geen dubbele tik: meteen
            else { tapSide = downSide; tapAt = now; }                         // even wachten op een tweede
          }
          downSide = 0;
        }
      } else if (raw) {
        downSide = raw; t0 = now; longDone = false;
      }
      side = 0;
    }
  }
  if (direct) return side;
  if (pulseSide) {
    if (reader && !pulseEnd) pulseEnd = now + TOUCH_TAP_MS;
    if ((pulseEnd && (long)(pulseEnd - now) <= 0) || now - pulseAt > TOUCH_TAP_KEEP_MS) pulseSide = 0;
  }
  return pulseSide;
}

byte touch_side() { return touch_update(true); }
static void touch_poll() { touch_update(false); }

bool boot_button_pressed() { return digitalRead(PIN_BOOT_BTN) == LOW; }

