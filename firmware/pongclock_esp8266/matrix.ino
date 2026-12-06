// Matrix-modus: 5 s intro met Matrix-tekens, daarna de klassieke "digitale regen"
// (puntjes) met de tijd die zich ontcijfert — zoals vóór de teken-regen.

#define MATRIX_DROPS      24       // een stroom op elke tweede kolom
#define MATRIX_BOX_X1     10
#define MATRIX_BOX_X2     36
#define MATRIX_BOX_Y1      3
#define MATRIX_BOX_Y2     11
#define MATRIX_INTRO_MS 5000UL     // intro-duur
#define MATRIX_GLYPHS      24

// 5×7 Matrix-tekens (katakana-achtig), alleen voor de intro
static const uint8_t MATRIX_CHAR[MATRIX_GLYPHS][5] PROGMEM = {
  { 0x3E, 0x08, 0x08, 0x08, 0x3E },
  { 0x00, 0x22, 0x7F, 0x22, 0x00 },
  { 0x0C, 0x30, 0x40, 0x30, 0x0C },
  { 0x3E, 0x49, 0x49, 0x49, 0x41 },
  { 0x7F, 0x08, 0x14, 0x22, 0x41 },
  { 0x7F, 0x40, 0x40, 0x40, 0x40 },
  { 0x7F, 0x08, 0x08, 0x08, 0x7F },
  { 0x3E, 0x41, 0x41, 0x41, 0x3E },
  { 0x7F, 0x49, 0x49, 0x49, 0x36 },
  { 0x22, 0x41, 0x49, 0x49, 0x36 },
  { 0x7F, 0x40, 0x20, 0x10, 0x08 },
  { 0x63, 0x14, 0x08, 0x14, 0x63 },
  { 0x41, 0x41, 0x7F, 0x41, 0x41 },
  { 0x7F, 0x08, 0x3E, 0x41, 0x3E },
  { 0x7F, 0x02, 0x0C, 0x02, 0x7F },
  { 0x40, 0x3F, 0x01, 0x01, 0x7E },
  { 0x7C, 0x08, 0x08, 0x08, 0x7C },
  { 0x7F, 0x09, 0x09, 0x09, 0x06 },
  { 0x3F, 0x40, 0x38, 0x40, 0x3F },
  { 0x7E, 0x01, 0x01, 0x01, 0x7E },
  { 0x1C, 0x22, 0x41, 0x22, 0x1C },
  { 0x06, 0x09, 0x09, 0x09, 0x7F },
  { 0x00, 0x41, 0x7F, 0x41, 0x00 },
  { 0x30, 0x49, 0x49, 0x49, 0x30 },
};

static void matrix_new_drop(MatrixDrop &d, bool start) {
  d.head = -1 - (int)random(0, start ? 16 : 12);
  d.len = random(4, 11);
  d.speed = random(1, 4);
}

static void matrix_put_glyph(uint16_t *img, int x, int y0, byte which) {
  if (x < 0 || x > X_MAX - 4) return;
  for (byte col = 0; col < 5; col++) {
    byte dots = pgm_read_byte_near(&MATRIX_CHAR[which % MATRIX_GLYPHS][col]);
    int px = x + col;
    if (px < 0 || px > X_MAX) continue;
    for (byte row = 0; row < 7; row++) {
      int py = y0 + row;
      if (py < 0 || py > Y_MAX) continue;
      if (dots & (64 >> row)) img[px] |= 1 << py;
    }
  }
}

// cijfer (of willekeurig teken tijdens het ontcijferen) uit myfont
static void matrix_glyph(uint16_t *img, byte x, byte glyph) {
  for (byte col = 0; col < 5; col++) {
    byte dots = pgm_read_byte_near(&myfont[glyph][col]);
    for (byte row = 0; row < 7; row++)
      if (dots & (64 >> row)) img[x + col] |= 1 << (4 + row);
  }
}

static void matrix_flush(const uint16_t *img, uint16_t *shown) {
  for (byte x = 0; x <= X_MAX; x++) {
    uint16_t diff = img[x] ^ shown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img[x] >> y) & 1);
    shown[x] = img[x];
  }
}

void matrix_clock() {
  cls();
  static uint16_t img[48], shown[48];
  static const byte digitX[4] = { 11, 17, 25, 31 };
  MatrixDrop drop[MATRIX_DROPS];
  for (byte i = 0; i < MATRIX_DROPS; i++) matrix_new_drop(drop[i], true);
  memset(shown, 0, sizeof(shown));

  int digit[4] = { -2, -2, -2, -2 };
  byte decode[4] = { 0, 0, 0, 0 };
  byte noise[4] = { 31, 31, 31, 31 };
  unsigned int tick = 0;
  unsigned long lastFrame = 0;
  unsigned long introStart = millis();
  bool intro = true;

  // intro: 6 spaarzame kolommen met Matrix-tekens
  byte introX[6], introCh[6], introY[6], introSpd[6];
  for (byte i = 0; i < 6; i++) {
    introX[i] = i * 8 + random(0, 3);
    introCh[i] = random(0, MATRIX_GLYPHS);
    introY[i] = random(0, 10);
    introSpd[i] = random(2, 5);
  }

  while (run_mode()) {
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    get_time();
    if (millis() - lastFrame < MATRIX_FRAME_MS) { delay(5); continue; }
    lastFrame = millis();
    tick++;

    if (intro && millis() - introStart >= MATRIX_INTRO_MS) {
      intro = false;
      cls();
      memset(shown, 0, sizeof(shown));
      for (byte i = 0; i < MATRIX_DROPS; i++) matrix_new_drop(drop[i], true);
      for (byte n = 0; n < 4; n++) { digit[n] = -2; decode[n] = 0; }
    }

    memset(img, 0, sizeof(img));

    if (intro) {
      // 5 seconden: Matrix-tekens die langzaam naar beneden vallen (niet te druk)
      for (byte i = 0; i < 6; i++) {
        if (tick % introSpd[i] == 0) {
          introY[i]++;
          if (introY[i] > Y_MAX + 2) {
            introY[i] = -6;
            introX[i] = random(0, X_MAX - 4);
            introCh[i] = random(0, MATRIX_GLYPHS);
            introSpd[i] = random(2, 5);
          } else if ((tick + i) % 7 == 0) {
            introCh[i] = random(0, MATRIX_GLYPHS);   // teken wisselt af en toe
          }
        }
        matrix_put_glyph(img, introX[i], (int)introY[i] - 6, introCh[i]);
        // korte staart: één zwakker teken erboven
        if (introY[i] > 2)
          matrix_put_glyph(img, introX[i], (int)introY[i] - 14, (introCh[i] + 3) % MATRIX_GLYPHS);
      }
    } else {
      // ---- klassieke Matrix-klok (v15.21-stijl): puntjes-regen ----
      for (byte i = 0; i < MATRIX_DROPS; i++) {
        MatrixDrop &d = drop[i];
        if (tick % d.speed == 0) d.head++;
        if (d.head - d.len > Y_MAX) matrix_new_drop(d, false);
        for (int k = 0; k < d.len; k++) {
          int y = d.head - k;
          if (y < 0 || y > Y_MAX) continue;
          byte flicker = (y * 5 + i * 3 + (tick >> 3)) % 4;
          bool on = k < 2 || (k < d.len / 2 + 1 ? flicker != 0 : flicker < 2);
          if (on) img[i * 2] |= 1 << y;
        }
      }

      for (byte x = MATRIX_BOX_X1; x <= MATRIX_BOX_X2; x++)
        for (byte y = MATRIX_BOX_Y1; y <= MATRIX_BOX_Y2; y++) img[x] &= ~(1 << y);

      byte hours = rtc[2];
      if (hours > 12) hours = hours - ampm * 12;
      if (hours < 1) hours = hours + ampm * 12;
      int now[4] = { (ampm && hours < 10) ? -1 : hours / 10, hours % 10, rtc[1] / 10, rtc[1] % 10 };
      for (byte n = 0; n < 4; n++) {
        if (now[n] != digit[n]) {
          decode[n] = (digit[n] == -2 ? 14 : 8) + n * 5;
          digit[n] = now[n];
        }
        if (digit[n] < 0) { decode[n] = 0; continue; }
        if (decode[n]) {
          decode[n]--;
          if (tick & 1) noise[n] = random(1, 27) + (random(0, 3) ? 0 : 40);
          if (decode[n]) { matrix_glyph(img, digitX[n], noise[n]); continue; }
        }
        matrix_glyph(img, digitX[n], 31 + digit[n]);
      }
      if (!(rtc[0] & 1)) img[23] |= (1 << 6) | (1 << 8);
    }

    matrix_flush(img, shown);
    delay(1);
  }
  fade_down();
}
