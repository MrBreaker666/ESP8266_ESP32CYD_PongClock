// Life-modus: Conway's Game of Life over het hele scherm. De tijd (kleine cijfers, midden) staat er
// altijd bovenop; cellen vlak rond de cijfers sterven, zodat de tijd leesbaar blijft. Staat het
// patroon stil, loopt het dood of duurt het te lang, dan begint er een nieuw willekeurig patroon.
// Alles beweegt alleen als de icoontjes mogen bewegen ("Icoontjes bewegen"); de tijd klopt altijd.

#define LF_STEP_MS     250
#define LF_RESEED_MS   90000UL     // uiterlijk elke anderhalve minuut een nieuw patroon
#define LF_HIST        6

static uint16_t lfCells[48], lfTime[48], lfHalo[48], lfShown[48];

static void lf_build_time() {
  get_time();
  memset(lfTime, 0, sizeof(lfTime));
  memset(lfHalo, 0, sizeof(lfHalo));
  byte hours = rtc[2] % 24;
  if (ampm) { if (hours > 12) hours -= 12; if (hours < 1) hours = 12; }
  static const byte xs[4] = { 15, 19, 27, 31 };
  byte digit[4] = { (byte)(hours / 10), (byte)(hours % 10), (byte)(rtc[1] / 10), (byte)(rtc[1] % 10) };
  for (byte n = 0; n < 4; n++) {
    if (n == 0 && ampm && hours < 10) continue;
    for (byte col = 0; col < 3; col++) {
      byte dots = pgm_read_byte_near(&mytinyfont[digit[n] + 31][col]);
      for (byte row = 0; row < 5; row++)
        if (dots & (16 >> row)) lfTime[xs[n] + col] |= 1 << (5 + row);
    }
  }
  lfTime[24] |= (1 << 6) | (1 << 8);
  for (byte n = 0; n < 4; n++) {                      // donkere vakjes (met 1 punt marge) rond de cijfers
    if (n == 0 && ampm && hours < 10) continue;
    for (byte x = xs[n] - 1; x <= xs[n] + 3; x++) lfHalo[x] |= 0x07F0;       // rijen 4..10
  }
  for (byte x = 23; x <= 25; x++) lfHalo[x] |= 0x07F0;            // dubbele punt
  for (byte x = 0; x < 48; x++) lfCells[x] &= ~lfHalo[x];
}

static void lf_seed() {
  for (byte x = 0; x < 48; x++) {
    uint16_t c = 0;
    for (byte y = 0; y < 16; y++) if (random(0, 100) < 30) c |= 1 << y;
    lfCells[x] = c & ~lfHalo[x];
  }
}

static unsigned lf_pop() {
  unsigned n = 0;
  for (byte x = 0; x < 48; x++) for (uint16_t c = lfCells[x]; c; c &= c - 1) n++;
  return n;
}

static uint32_t lf_hash() {
  uint32_t h = 2166136261UL;
  for (byte x = 0; x < 48; x++) { h ^= lfCells[x]; h *= 16777619UL; }
  return h;
}

static void lf_step() {
  static uint16_t nx[48];
  for (byte x = 0; x < 48; x++) {
    uint16_t l = lfCells[(x + 47) % 48], c = lfCells[x], r = lfCells[(x + 1) % 48], out = 0;
    for (byte y = 0; y < 16; y++) {
      byte u = (y + 15) & 15, d = (y + 1) & 15;
      byte n = ((l >> u) & 1) + ((l >> y) & 1) + ((l >> d) & 1) + ((c >> u) & 1) + ((c >> d) & 1)
             + ((r >> u) & 1) + ((r >> y) & 1) + ((r >> d) & 1);
      if (n == 3 || (n == 2 && ((c >> y) & 1))) out |= 1 << y;
    }
    nx[x] = out & ~lfHalo[x];
  }
  memcpy(lfCells, nx, sizeof(nx));
}

static void lf_flush() {
  for (byte x = 0; x < 48; x++) {
    uint16_t img = lfCells[x] | lfTime[x], diff = img ^ lfShown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img >> y) & 1);
    lfShown[x] = img;
  }
}

void life() {
  cls();
  set_next_date();
  memset(lfShown, 0, sizeof(lfShown));
  memset(lfCells, 0, sizeof(lfCells));
  lf_build_time();
  lf_seed();
  byte mins = rtc[1];
  uint32_t hist[LF_HIST] = { 0 };
  byte hn = 0, still = 0;
  unsigned long last = millis(), seeded = millis();
  lf_flush();

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) { memset(lfShown, 0, sizeof(lfShown)); lf_build_time(); lf_flush(); }
    bool dirty = false;
    if (mins != rtc[1]) { mins = rtc[1]; lf_build_time(); dirty = true; }
    unsigned long now = millis();
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_active()));
    if (moves && now - last >= LF_STEP_MS) {
      last = now;
      lf_step();
      uint32_t h = lf_hash();
      bool seen = false;
      for (byte i = 0; i < LF_HIST; i++) if (hist[i] == h) seen = true;
      hist[hn++ % LF_HIST] = h;
      still = seen ? still + 1 : 0;
      if (still >= 6 || lf_pop() < 10 || now - seeded > LF_RESEED_MS) {
        lf_seed(); seeded = now; still = 0;
        memset(hist, 0, sizeof(hist));
      }
      dirty = true;
    }
    if (dirty) lf_flush();
    delay(2);
  }
}
