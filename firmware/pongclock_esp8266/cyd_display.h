// CYD: scherm en touch. Wordt alleen voor de ESP32 (CYD) gebruikt; zie pongclock_esp8266.ino.
// Wordt midden in pongclock_esp8266.ino ingevoegd (gebruikt de globale waarden van daar).

// ****** CYD: virtueel LED-paneel op het TFT-scherm ******
// De rest van de firmware denkt nog steeds dat er twee HT1632C-chips zijn (48x16 LED's). Wat voorheen
// via ht1632_senddata() naar een chip ging, tekenen we hier als ronde "LED's" op het 320x240 scherm.
// ht1632_shadowram[] (verderop) blijft het beeldgeheugen; cyd_shown[] onthoudt wat er nu op het
// scherm staat, zodat we alleen LED's tekenen die echt veranderen.

static TFT_eSPI tft;
#if BOARD_TDECK
// ---- T-Deck: capacitieve touch (GT911 via I2C) met dezelfde vorm als de XPT2046-bibliotheek ----
// touched() en getPoint() werken zoals bij de CYD, zodat de rest van de code (ook het Home Assistant-scherm en
// de kalibratie) niets hoeft te weten. De "ruwe" waarde is de schermpixel x 10 (liggend scherm, voor spiegelen
// zie TOUCH_SWAP_LR en HD_TOUCH_FLIP_Y in config.h). De GT911 zelf staat rechtop (240 x 320): x en y wisselen.
struct TS_Point {
  int16_t x, y, z;
  TS_Point(int16_t ax = 0, int16_t ay = 0, int16_t az = 0) : x(ax), y(ay), z(az) {}
};
class TDeckTouch {
  uint8_t addr = 0;                         // 0x5D of 0x14 (hangt af van de INT-pin bij het opstarten)
  bool down = false;
  int16_t px = 0, py = 0;
  unsigned long at = 0, polled = 0;
  bool rd(uint16_t reg, uint8_t *b, uint8_t n) {
    Wire.beginTransmission(addr);
    Wire.write(reg >> 8); Wire.write(reg & 0xFF);
    if (Wire.endTransmission() != 0) return false;
    if (Wire.requestFrom(addr, n) != n) return false;
    for (uint8_t i = 0; i < n; i++) b[i] = Wire.read();
    return true;
  }
  void wr(uint16_t reg, uint8_t v) {
    Wire.beginTransmission(addr);
    Wire.write(reg >> 8); Wire.write(reg & 0xFF); Wire.write(v);
    Wire.endTransmission();
  }
  void poll() {
    unsigned long now = millis();
    if (!addr || now - polled < 4) return;
    polled = now;
    uint8_t st;
    if (!rd(0x814E, &st, 1)) return;
    if (!(st & 0x80)) {                     // nog geen nieuwe meting: oude stand houden (even)
      if (down && now - at > 120) down = false;
      return;
    }
    uint8_t n = st & 0x0F, b[4];
    if (n >= 1 && n <= 5 && rd(0x8150, b, 4)) {
      int16_t rx = b[0] | (b[1] << 8), ry = b[2] | (b[3] << 8);
      px = ry * 10; py = rx * 10;             // rechtop -> liggend
      down = true; at = now;
    } else down = false;
    wr(0x814E, 0);                           // meting gelezen
  }
public:
  bool begin() {
    const uint8_t adr[2] = { 0x5D, 0x14 };
    for (uint8_t a : adr) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { addr = a; break; }
    }
    Serial.printf("touch: GT911 %s (0x%02X)\n", addr ? "gevonden" : "NIET gevonden", addr);
    return addr != 0;
  }
  bool touched() { poll(); return down; }
  TS_Point getPoint() { poll(); return TS_Point(px, py, down ? 1000 : 0); }
};
static TDeckTouch touchPanel;

// ---- T-Deck: toetsenbord en trackball als knop A en B ----
// Toets A (of a) = knop A, toets B (of b) = knop B, H = Home Assistant-scherm. Trackball naar links = knop A,
// naar rechts = knop B; klikken op de trackball = BOOT-knop (zelfde GPIO0). Een toets telt als een korte tik
// op de linker- of rechterhelft van het scherm (KEY_PRESS_MS), dus ook in de menu's werkt het zoals de touch.
static volatile uint8_t tbLeft = 0, tbRight = 0;
static volatile unsigned long tbAt = 0;
static void IRAM_ATTR tb_left_isr()  { tbLeft++;  tbAt = millis(); }
static void IRAM_ATTR tb_right_isr() { tbRight++; tbAt = millis(); }
static unsigned long keyUntil = 0;
static byte keySide = 0;
static bool kbPresent = true;
static bool keyHaReq = false;               // toets H: touch_update() opent het Home Assistant-scherm
static void key_press(byte side) { keySide = side; keyUntil = millis() + KEY_PRESS_MS; }

static void tdeck_keys() {
  static unsigned long lastKb = 0;
  static byte kbFails = 0;
  unsigned long now = millis();
  if (kbPresent && now - lastKb >= 30) {
    lastKb = now;
    if (Wire.requestFrom((uint8_t)KB_ADDR, (uint8_t)1) == 1) {
      kbFails = 0;
      char c = Wire.read();
      if (c == 'a' || c == 'A') key_press(1);
      else if (c == 'b' || c == 'B') key_press(2);
      else if (c == 'h' || c == 'H') keyHaReq = true;
      if (c) Serial.printf("toets: 0x%02X\n", (uint8_t)c);
    } else if (++kbFails > 50) {             // geen toetsenbord: niet meer vragen
      kbPresent = false;
      Serial.println(F("toetsenbord: niet gevonden"));
    }
  }
  if (tbLeft || tbRight) {
    if (now - tbAt > 300) { tbLeft = tbRight = 0; }      // te weinig beweging: vergeten
    else if (tbLeft >= TB_STEPS) { tbLeft = tbRight = 0; key_press(1); }
    else if (tbRight >= TB_STEPS) { tbLeft = tbRight = 0; key_press(2); }
  }
}
#else
static SPIClass touchSpi(VSPI);
static XPT2046_Touchscreen touchPanel(TOUCH_CS, TOUCH_IRQ);
#endif
static byte cyd_shown[NUM_DISPLAYS * 96];   // per adres: welke 4 LED's nu op het scherm aan staan
static bool cyd_leds_on = true;             // HT1632_CMD_LEDON / LEDOFF
static byte cyd_pwm = 15;                   // laatst gekozen helderheid 0-15

// kleuren per kolom (bij "Regenboog" verschilt elke kolom), berekend door cyd_make_colors()
static uint16_t cyd_on[48], cyd_off[48];
static uint16_t cyd_accent = 0xFC00;       // hoofdkleur, voor lijst en tekst
static bool hdActive = false;              // Home Assistant-scherm open: de klok tekent dan niet (zie hadash.ino)
static bool cydAna = false;                // modus Analoog: de wijzerplaat staat op het scherm in plaats van de LED's
static void cyd_redraw_all();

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
    {255,   0,   0},   // rood (zoals de rode LED's van de Sure 2416, 625-630 nm: dieper dan het rood
                       // van een scherm, dus zuiver rood is het dichtstbij; een beetje groen maakt het oranjer)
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
  if (cydAna) { cydAna = false; cyd_redraw_all(); }   // iets anders tekent LED's (datum, melding, menu): LED-paneel terug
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

// ---- modus Analoog (analoog.ino): grote wijzerplaat links, dag en datum (en eventueel de tijd in cijfers) rechts ----
#define ANA_CX   112                       // midden van de wijzerplaat
#define ANA_CY   120
#define ANA_R    104                       // straal van de buitenste ring
#define ANA_COLX 226                       // tekstkolom rechts: van hier tot de rand
#define ANA_COLC 273                       // midden van de tekstkolom

static void cyd_ana_hands() {
  tft.fillCircle(ANA_CX, ANA_CY, ANA_R - 19, SCREEN_BG);  // binnen de streepjes: oude wijzers weg
  int h = rtc[2], m = rtc[1];
  float am = m * 6.0f * DEG_TO_RAD, ah = ((h % 12) * 30.0f + m * 0.5f) * DEG_TO_RAD;
  float lh = ANA_R * 0.52f, lm = ANA_R * 0.80f;
  tft.drawWedgeLine(ANA_CX, ANA_CY, ANA_CX + sinf(ah) * lh, ANA_CY - cosf(ah) * lh, 5.0f, 2.0f, cyd_accent, SCREEN_BG);
  tft.drawWedgeLine(ANA_CX, ANA_CY, ANA_CX + sinf(am) * lm, ANA_CY - cosf(am) * lm, 3.5f, 1.5f, cyd_accent, SCREEN_BG);
  tft.fillCircle(ANA_CX, ANA_CY, 7, cyd_accent);
  tft.fillCircle(ANA_CX, ANA_CY, 2, SCREEN_BG);
}

static void cyd_ana_text() {
  tft.fillRect(ANA_COLX, 0, 320 - ANA_COLX, 240, SCREEN_BG);
  byte dow = rtc[3];
  char day[3] = { (char)toupper(days[dow][1]), (char)toupper(days[dow][2]), 0 };
  char date[8];
  snprintf(date, sizeof(date), "%02d-%02d", rtc[4], rtc[5]);
  tft.setTextFont(1);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(cyd_accent, SCREEN_BG);
  if (ana_digital()) {
    byte h = rtc[2];
    if (ampm) { h %= 12; if (h == 0) h = 12; }
    char t[8];
    if (ampm) snprintf(t, sizeof(t), "%d:%02d", h, rtc[1]);
    else snprintf(t, sizeof(t), "%02d:%02d", h, rtc[1]);
    tft.setTextSize(3);                                   // 18 x 24 per teken: "09:51" is 90 breed
    tft.drawString(t, ANA_COLC, 64);
    tft.drawFastHLine(ANA_COLX + 14, 94, 320 - ANA_COLX - 28, cyd_off[24]);
    tft.setTextSize(4);
    tft.drawString(day, ANA_COLC, 130);
    tft.setTextSize(3);
    tft.drawString(date, ANA_COLC, 176);
  } else {
    tft.setTextSize(4);                                   // 24 x 32 per teken
    tft.drawString(day, ANA_COLC, 96);
    tft.setTextSize(3);
    tft.drawString(date, ANA_COLC, 146);
  }
}

static void cyd_ana_full() {
  tft.fillScreen(SCREEN_BG);
  for (int i = 0; i < 3; i++) tft.drawCircle(ANA_CX, ANA_CY, ANA_R - i, cyd_accent);   // ring
  for (int i = 0; i < 60; i++) {
    float a = i * 6.0f * DEG_TO_RAD, sx = sinf(a), cx = -cosf(a);
    if (i % 5) tft.fillCircle(ANA_CX + lroundf(sx * (ANA_R - 9)), ANA_CY + lroundf(cx * (ANA_R - 9)), 1, cyd_accent);
    else tft.drawWideLine(ANA_CX + sx * (ANA_R - 17), ANA_CY + cx * (ANA_R - 17), ANA_CX + sx * (ANA_R - 6),
                          ANA_CY + cx * (ANA_R - 6), (i % 15) ? 3.0f : 5.0f, cyd_accent, SCREEN_BG);
  }
  cyd_ana_hands();
  cyd_ana_text();
}

// Vanuit analog_clock(), elke ronde: de wijzerplaat neerzetten (als het LED-paneel er nog stond) of bijwerken
// (een nieuwe minuut). Niet zolang het Home Assistant-scherm open is: bij het sluiten tekent cyd_redraw_all() alles.
void cyd_ana_show(bool changed) {
  if (hdActive) return;
  if (!cydAna) {
    cls();                                  // LED-beeld leeg, zodat er na de wijzerplaat niets ouds terugkomt
    cydAna = true;
    cyd_ana_full();
    return;
  }
  if (changed) { cyd_ana_hands(); cyd_ana_text(); }
}

// modus Analoog stopt: terug naar het (lege) LED-paneel
void cyd_ana_leave() {
  if (!cydAna) return;
  cydAna = false;
  if (!hdActive) cyd_redraw_all();
}

// hele scherm opnieuw: achtergrond, lijst en alle LED's zoals ze nu staan (of de wijzerplaat, in de modus Analoog)
static void cyd_redraw_all() {
  if (cydAna) { cyd_ana_full(); return; }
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
#if BOARD_TDECK
  pinMode(PIN_POWERON, OUTPUT); digitalWrite(PIN_POWERON, HIGH);   // randapparatuur aan
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);       // SD-kaart en LoRa niet op de SPI-bus
  pinMode(PIN_RADIO_CS, OUTPUT); digitalWrite(PIN_RADIO_CS, HIGH);
  pinMode(TFT_MISO, INPUT_PULLUP);
  delay(100);                               // scherm, touch en toetsenbord even laten opstarten
#else
  // RGB-LED op de achterkant uit (actief laag)
  pinMode(PIN_RGB_R, OUTPUT); digitalWrite(PIN_RGB_R, HIGH);
  pinMode(PIN_RGB_G, OUTPUT); digitalWrite(PIN_RGB_G, HIGH);
  pinMode(PIN_RGB_B, OUTPUT); digitalWrite(PIN_RGB_B, HIGH);
#endif

  tft.init();
#if BOARD_TDECK && TDECK_LILYGO_INIT
  // Init-reeks uit de T-Deck-voorbeelden van LilyGO (UnitTest.ino, lcd_st7789v): andere gamma en spanningen dan
  // de standaard van TFT_eSPI. LilyGO: "T-Deck-Plus and T-Deck display panels are different".
  {
    static const uint8_t seq[] = {        // commando, aantal data (+0x80 = daarna 120 ms wachten), data
      0x01, 0x80, 0x11, 0x80, 0x3A, 1, 0x05, 0x36, 1, 0x55,
      0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33, 0xB7, 1, 0x75, 0xBB, 1, 0x1A, 0xC0, 1, 0x2C, 0xC2, 1, 0x01,
      0xC3, 1, 0x13, 0xC4, 1, 0x20, 0xC6, 1, 0x0F, 0xD0, 2, 0xA4, 0xA1, 0xD6, 1, 0xA1,
      0xE0, 14, 0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38, 0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30,
      0xE1, 14, 0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37, 0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x3E,
      0x21, 0, 0x29, 0 };
    for (size_t i = 0; i < sizeof(seq); ) {
      uint8_t cmd = seq[i++], len = seq[i++];
      tft.writecommand(cmd);
      for (uint8_t j = 0; j < (len & 0x7F); j++) tft.writedata(seq[i++]);
      if (len & 0x80) delay(120);
    }
  }
#endif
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

#if BOARD_TDECK
  Wire.begin(PIN_SDA, PIN_SCL);
  pinMode(PIN_TOUCH_INT, INPUT);
  touchPanel.begin();
  const uint8_t tb[4] = { PIN_TB_UP, PIN_TB_DOWN, PIN_TB_LEFT, PIN_TB_RIGHT };
  for (uint8_t p : tb) pinMode(p, INPUT_PULLUP);
  attachInterrupt(PIN_TB_LEFT, tb_left_isr, FALLING);
  attachInterrupt(PIN_TB_RIGHT, tb_right_isr, FALLING);
#else
  touchSpi.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  touchPanel.begin(touchSpi);
  touchPanel.setRotation(DISPLAY_ROTATION);
#endif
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
#if BOARD_TDECK
  tdeck_keys();                             // toetsenbord en trackball: een korte "tik" links of rechts
  if (keySide && (long)(keyUntil - millis()) > 0) return keySide;
  keySide = 0;
#endif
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
#if BOARD_TDECK
    if (keyHaReq) { keyHaReq = false; if (touchLongOk && !hdActive) touchLongReq = true; }
#endif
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

