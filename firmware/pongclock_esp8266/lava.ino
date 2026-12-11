// Lava-modus: een lavalamp. Vier blobs drijven langzaam over het scherm, smelten samen en vallen
// weer uiteen. De tijd (kleine cijfers) staat er in het midden bovenop; om de cijfers heen blijft
// een smalle donkere rand, zodat de tijd leesbaar blijft.
// Beweegt alleen als de icoontjes mogen bewegen ("Icoontjes bewegen"); de tijd klopt altijd.

#define LV_FRAME_MS   110
#define LV_BALLS        4

static uint16_t lvTime[48], lvHalo[48], lvShown[48];
static unsigned long lvT = 0;            // stand van de lava; blijft bewaard als lava() opnieuw start
static bool lvStarted = false;

static void lv_build_time() {
  get_time();
  memset(lvTime, 0, sizeof(lvTime));
  memset(lvHalo, 0, sizeof(lvHalo));
  byte hours = rtc[2] % 24;
  if (ampm) { if (hours > 12) hours -= 12; if (hours < 1) hours = 12; }
  static const byte xs[4] = { 15, 19, 27, 31 };
  byte digit[4] = { (byte)(hours / 10), (byte)(hours % 10), (byte)(rtc[1] / 10), (byte)(rtc[1] % 10) };
  for (byte n = 0; n < 4; n++) {
    if (n == 0 && ampm && hours < 10) continue;
    for (byte col = 0; col < 3; col++) {
      byte dots = pgm_read_byte_near(&mytinyfont[digit[n] + 31][col]);
      for (byte row = 0; row < 5; row++)
        if (dots & (16 >> row)) lvTime[xs[n] + col] |= 1 << (5 + row);
    }
  }
  lvTime[24] |= (1 << 6) | (1 << 8);
  for (byte n = 0; n < 4; n++) {                      // donkere vakjes (met 1 punt marge) rond de cijfers
    if (n == 0 && ampm && hours < 10) continue;
    for (byte x = xs[n] - 1; x <= xs[n] + 3; x++) lvHalo[x] |= 0x07F0;       // rijen 4..10
  }
  for (byte x = 23; x <= 25; x++) lvHalo[x] |= 0x07F0;            // dubbele punt
}

// de blobs: elke heeft een eigen straal, snelheid en beginfase (perioden van ongeveer 25 tot 50 s)
static const float LV_R2[LV_BALLS]  = { 20.0f, 14.0f, 17.0f, 11.0f };
static const float LV_WX[LV_BALLS]  = { 0.00023f, 0.00031f, 0.00017f, 0.00027f };
static const float LV_WY[LV_BALLS]  = { 0.00041f, 0.00029f, 0.00047f, 0.00035f };
static const float LV_PH[LV_BALLS]  = { 0.0f, 1.9f, 3.7f, 5.1f };

static void lv_frame(unsigned long t, uint16_t *img) {
  float bx[LV_BALLS], by[LV_BALLS];
  for (byte i = 0; i < LV_BALLS; i++) {
    bx[i] = 23.5f + 21.0f * sinf(t * LV_WX[i] + LV_PH[i]);
    by[i] = 7.5f + 5.5f * sinf(t * LV_WY[i] + LV_PH[i] * 1.7f);
  }
  for (byte x = 0; x < 48; x++) {
    uint16_t col = 0;
    for (byte y = 0; y < 16; y++) {
      float f = 0;
      for (byte i = 0; i < LV_BALLS; i++) {
        float dx = x - bx[i], dy = (y - by[i]) * 1.15f;                 // iets rekken: punten zijn niet vierkant genoeg
        f += LV_R2[i] / (dx * dx + dy * dy + 1.0f);
      }
      if (f >= 1.0f) col |= 1 << y;
    }
    img[x] = (col & ~lvHalo[x]) | lvTime[x];
  }
}

static void lv_flush(const uint16_t *img) {
  for (byte x = 0; x < 48; x++) {
    uint16_t diff = img[x] ^ lvShown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img[x] >> y) & 1);
    lvShown[x] = img[x];
  }
}

void lava() {
  // De lava loopt altijd door: ook als de modus opnieuw start (bijv. random kiest weer lava, of na
  // de datum of een melding) gaat het patroon verder waar het was. Alleen de eerste keer een
  // willekeurige beginstand. Geen cls(): alle punten worden direct overschreven, dus geen zwarte flits.
  set_next_date();
  lv_build_time();
  static uint16_t img[48];
  if (!lvStarted) { lvT = random(0, 40000); lvStarted = true; }
  unsigned long t = lvT, last = millis();
  byte mins = rtc[1];
  lv_frame(t, img);
  for (byte x = 0; x < 48; x++) lvShown[x] = ~img[x];     // alles opnieuw tekenen (scherm is onbekend)
  lv_flush(img);

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    bool dirty = false;
    if (check_show_date()) { memset(lvShown, 0, sizeof(lvShown)); lv_build_time(); dirty = true; }   // datum laat een leeg scherm achter
    if (mins != rtc[1]) { mins = rtc[1]; lv_build_time(); dirty = true; }
    unsigned long now = millis();
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_quiet()));
    if (moves && now - last >= LV_FRAME_MS) { t += now - last; lvT = t; last = now; dirty = true; }
    else if (!moves) last = now;
    if (dirty) { lv_frame(t, img); lv_flush(img); }
    delay(2);
  }
}
