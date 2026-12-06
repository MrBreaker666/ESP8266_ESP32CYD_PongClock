// Kerst-modus: links een kerstboom met lichtjes (vaste gaatjes in de boom, niets beweegt in de boom), rechts de kleine klok, en over het
// hele scherm valt sneeuw. Sneeuw die niet op de tijd of de boom valt blijft liggen als een laagje
// onderaan (maximaal 2 rijen) dat na een tijdje weer wegsmelt. Sneeuw die de cijfers of de boom
// raakt verdwijnt, dus de tijd blijft altijd leesbaar.
// Alles beweegt alleen als de icoontjes mogen bewegen (instelling "Icoontjes bewegen"); de tijd
// klopt altijd.

#define KR_STEP_MS   130
#define KR_FLAKES     14
#define KR_TX          1          // linker kolom van de boom
#define KR_TY          2          // bovenste rij van de boom
#define KR_PILE_MAX    2          // sneeuwlaagje: maximaal 2 rijen

// boom: 10 rijen takken (11 breed) en 2 rijen stam
static const char *const KR_TREE[12] = {
  ".....#.....", "....###....", "...#####...", "....###....", "...#####...", "..#######..",
  "...#####...", "..#######..", ".#########.", "###########", "....###....", "....###...." };
// lichtjes: plekken (kolom, rij binnen de boom) die uit de boom zijn weggelaten (blijven vast)
static const byte KR_LX[8] = { 4, 6, 3, 7, 4, 2, 8, 5 };
static const byte KR_LY[8] = { 2, 4, 5, 5, 7, 8, 8, 9 };

// de tijd als punten (bit 0 = bovenste rij), rechts naast de boom
static byte kr_build_time(uint16_t *img) {
  get_time();
  memset(img, 0, 48 * 2);
  byte hours = rtc[2] % 24;
  if (ampm) {
    if (hours > 12) hours -= 12;
    if (hours < 1) hours = 12;
  }
  static const byte xs[4] = { 22, 26, 33, 37 };
  byte digit[4] = { (byte)(hours / 10), (byte)(hours % 10), (byte)(rtc[1] / 10), (byte)(rtc[1] % 10) };
  for (byte n = 0; n < 4; n++) {
    if (n == 0 && ampm && hours < 10) continue;
    for (byte col = 0; col < 3; col++) {
      byte dots = pgm_read_byte_near(&mytinyfont[digit[n] + 31][col]);
      for (byte row = 0; row < 5; row++)
        if (dots & (16 >> row)) img[xs[n] + col] |= 1 << (5 + row);
    }
  }
  img[30] |= (1 << 6) | (1 << 8);                              // dubbele punt staat stil
  return rtc[1];
}

static void kr_flush(const uint16_t *timeImg, const uint16_t *treeCol, const byte *pile,
                     const byte *fx, const byte *fy, uint16_t *shown) {
  static uint16_t img[48];
  for (byte x = 0; x < 48; x++) {
    img[x] = timeImg[x] | treeCol[x];
    for (byte k = 0; k < pile[x]; k++) img[x] |= 1 << (15 - k);
  }
  for (byte i = 0; i < 8; i++)                                 // lichtjes: vaste gaatjes in de boom
    img[KR_TX + KR_LX[i]] &= ~(1 << (KR_TY + KR_LY[i]));
  for (byte i = 0; i < KR_FLAKES; i++)
    if (fy[i] < 16) img[fx[i]] |= 1 << fy[i];
  for (byte x = 0; x < 48; x++) {
    uint16_t diff = img[x] ^ shown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img[x] >> y) & 1);
    shown[x] = img[x];
  }
}

void kerst() {
  cls();
  set_next_date();
  static uint16_t timeImg[48], treeCol[48], shown[48];
  static byte pile[48], fx[KR_FLAKES], fy[KR_FLAKES];
  memset(shown, 0, sizeof(shown));
  memset(pile, 0, sizeof(pile));
  memset(treeCol, 0, sizeof(treeCol));
  for (byte r = 0; r < 12; r++)
    for (byte c = 0; c < 11; c++)
      if (KR_TREE[r][c] == '#') treeCol[KR_TX + c] |= 1 << (KR_TY + r);
  for (byte i = 0; i < KR_FLAKES; i++) { fx[i] = 0; fy[i] = 255; }
  byte mins = kr_build_time(timeImg);
  byte tick = 0;
  bool melting = false;
  unsigned long last = millis();
  kr_flush(timeImg, treeCol, pile, fx, fy, shown);

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) {                                   // scherm is gewist: alles opnieuw tekenen
      memset(shown, 0, sizeof(shown));
      mins = kr_build_time(timeImg);
      kr_flush(timeImg, treeCol, pile, fx, fy, shown);
    }
    bool dirty = false;
    if (mins != rtc[1]) { mins = kr_build_time(timeImg); dirty = true; }
    unsigned long now = millis();
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_active()));
    if (moves && now - last >= KR_STEP_MS) {
      last = now;
      tick++;
      // vallen: elke vlok om de drie stappen een rij omlaag
      for (byte i = 0; i < KR_FLAKES; i++) {
        if (fy[i] >= 16 || (tick + i) % 3) continue;
        byte x = fx[i], y = fy[i];
        if (y + 1 >= 16 - pile[x]) {                           // op de grond of het laagje: blijft liggen
          if (pile[x] < KR_PILE_MAX) pile[x]++;
          fy[i] = 255;
          continue;
        }
        if (((timeImg[x] | treeCol[x]) >> (y + 1)) & 1) { fy[i] = 255; continue; }   // raakt tijd of boom: smelt
        fy[i] = y + 1;
        if (random(0, 4) == 0) {                               // af en toe een zijstap
          int nx = x + (random(0, 2) ? 1 : -1);
          if (nx >= 0 && nx < 48 && !(((timeImg[nx] | treeCol[nx]) >> fy[i]) & 1)) fx[i] = nx;
        }
      }
      // nieuwe vlok bovenin
      if (random(0, 100) < 22) {
        for (byte i = 0; i < KR_FLAKES; i++)
          if (fy[i] >= 16) {
            byte x = random(0, 48);
            if (!((timeImg[x] | treeCol[x]) & 1)) { fx[i] = x; fy[i] = 0; }
            break;
          }
      }
      // sneeuwlaagje: te veel sneeuw smelt weer tot er weinig over is
      unsigned total = 0;
      for (byte x = 0; x < 48; x++) total += pile[x];
      if (total >= 50) melting = true;
      if (total <= 20) melting = false;
      if (melting && tick % 2 == 0) {
        for (byte tries = 0; tries < 20; tries++) {
          byte x = random(0, 48);
          if (pile[x]) { pile[x]--; break; }
        }
      }
      dirty = true;
    }
    if (dirty) kr_flush(timeImg, treeCol, pile, fx, fy, shown);
    delay(1);
  }
  fade_down();
}
