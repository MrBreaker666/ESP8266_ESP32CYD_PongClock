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

static inline int cyd_px(byte x) { return LED_X0 + x * LED_PITCH; }
static inline int cyd_py(byte y) { return LED_Y0 + y * LED_PITCH; }

static void cyd_draw_led(byte x, byte y, bool on) {
  uint16_t c = on ? LED_COLOR_ON : LED_COLOR_OFF;
  if (LED_RADIUS > 0) tft.fillCircle(cyd_px(x), cyd_py(y), LED_RADIUS, c);
  else tft.fillRect(cyd_px(x) - LED_PITCH / 2 + 1, cyd_py(y) - LED_PITCH / 2 + 1, LED_PITCH - 1, LED_PITCH - 1, c);
}

// Achtergrondverlichting: HT1632-helderheid 0-15 -> PWM. 0 is bij de HT1632C nog zwak zichtbaar, hier ook.
static void cyd_backlight() {
  uint32_t duty = 0;
  if (cyd_leds_on) duty = BL_MIN + ((uint32_t)(cyd_pwm + 1) * (cyd_pwm + 1) * (255 - BL_MIN)) / 256;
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
  if (address >= 96) return;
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
      cyd_ring(4, LED_COLOR_ON);
      break;
    case 2:                                            // dubbele lijn
      cyd_ring(3, LED_COLOR_ON); cyd_ring(4, LED_COLOR_ON);
      cyd_ring(9, LED_COLOR_ON);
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

// Naambordje "Pong" midden in de bovenrand van de lijst (niet bij "Geen")
#define FRAME_TITLE "Pong"
static void cyd_draw_title(byte style) {
  if (style == 0) return;
  uint16_t plate = SCREEN_BG, text = LED_COLOR_ON, edge = LED_COLOR_ON;
  if (style == 3) { plate = tft.color565(45, 22, 8);  text = tft.color565(230, 180, 80); edge = tft.color565(150, 90, 40); }   // hout: koperen letters
  if (style == 4) { plate = tft.color565(40, 40, 45); text = tft.color565(230, 230, 235); edge = tft.color565(200, 200, 210); } // metaal
  if (style == 5) { plate = tft.color565(10, 45, 20); text = TFT_WHITE; edge = plate; }                                         // printplaat: witte opdruk
  const int w = 80, h = 22;
  int x = 160 - w / 2, y = FR_Y - 9 - h / 2;    // over de bovenrand heen
  tft.fillRoundRect(x, y, w, h, 4, plate);
  if (edge != plate) tft.drawRoundRect(x, y, w, h, 4, edge);
  tft.setTextFont(1);
  tft.setTextSize(2);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(text, plate);
  tft.drawString(FRAME_TITLE, 160, y + h / 2 + 1);
}

// hele scherm opnieuw: achtergrond, lijst en alle LED's zoals ze nu staan
static void cyd_redraw_all() {
  tft.fillScreen(SCREEN_BG);
  cyd_draw_frame(cyd_frame);
  cyd_draw_title(cyd_frame);
  for (byte i = 0; i < NUM_DISPLAYS * 96; i++) {
    byte x = (i / 96) * 24 + ((i % 96) >> 2), y0 = (i & 3) * 4;
    for (byte k = 0; k < 4; k++) cyd_draw_led(x, y0 + k, cyd_shown[i] & (8 >> k));
  }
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
  cyd_set_frame(wx._p[0]);                  // lijst uit de instellingen (settings_load() was al)

  touchSpi.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  touchPanel.begin(touchSpi);
  touchPanel.setRotation(DISPLAY_ROTATION);
  pinMode(PIN_BOOT_BTN, INPUT_PULLUP);
}

// Touch: 0 = niet aangeraakt, 1 = linkerhelft (knop A), 2 = rechterhelft (knop B).
// Hooguit elke 10 ms echt uitlezen; de knoppen worden in sommige lussen heel vaak gevraagd.
byte touch_side() {
  static unsigned long last = 0;
  static byte side = 0;
  if (millis() - last < 10) return side;
  last = millis();
  side = 0;
  if (touchPanel.touched()) {
    TS_Point p = touchPanel.getPoint();
    if (p.z >= TOUCH_MIN_Z) {
      bool left = p.x < TOUCH_SPLIT_X;
      if (TOUCH_SWAP_LR) left = !left;
      side = left ? 1 : 2;
    }
  }
  return side;
}

bool boot_button_pressed() { return digitalRead(PIN_BOOT_BTN) == LOW; }

