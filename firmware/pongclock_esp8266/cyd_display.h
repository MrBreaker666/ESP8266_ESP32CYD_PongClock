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
  for (byte x = 0; x <= X_MAX; x++)
    for (byte y = 0; y <= Y_MAX; y++) cyd_draw_led(x, y, false);
  memset(cyd_shown, 0, sizeof(cyd_shown));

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

