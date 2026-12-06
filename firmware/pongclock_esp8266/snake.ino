// Snake-modus: de kleine klok (zoals in de slaapstand, met iets meer ruimte tussen de cijfers)
// in het midden; eromheen kruipt een slang die appeltjes (losse punten) opzoekt en opeet.
// Elk appeltje maakt de slang een stukje langer (tot SN_MAX). Drie seconden voor de nieuwe minuut gaat
// hij af: hij loopt tegen zijn eigen lijf aan en knippert tot de nieuwe minuut begint. Dan komt de nieuwe
// tijd en begint een nieuw spel met een korte slang. De slang kruipt nooit over de cijfers: die staan in een vak
// (SN_BX0..SN_BX1 x SN_BY0..SN_BY1) waar hij omheen gaat. De weg naar het appeltje wordt
// met een kortste-padzoeker bepaald, dus hij loopt zich niet vast. Niets knippert.
// De slang beweegt niet buiten de tijden waarop de icoontjes mogen bewegen (instelling
// "Icoontjes bewegen": nooit / buiten de slaapperiode / altijd), de tijd blijft altijd kloppen.

#define SN_W         48
#define SN_H         16
#define SN_CELLS     (SN_W * SN_H)
#define SN_MIN        5          // beginlengte
#define SN_MAX       40          // langste slang (de arrays in logic.h hebben 41 plekken)
#define SN_STEP_MS  110
#define SN_BX0       11          // vak rond de tijd waar de slang niet komt
#define SN_BX1       35
#define SN_BY0        3
#define SN_BY1       11

static const int8_t SN_DX[4] = { 1, 0, -1, 0 };
static const int8_t SN_DY[4] = { 0, 1, 0, -1 };

static bool sn_in_box(byte x, byte y) {
  return x >= SN_BX0 && x <= SN_BX1 && y >= SN_BY0 && y <= SN_BY1;
}

static bool sn_on_body(const SnakeState &s, byte x, byte y, byte skipTail) {
  for (byte i = 0; i + skipTail < s.len; i++)
    if (s.x[i] == x && s.y[i] == y) return true;
  return false;
}

static void sn_place_apple(SnakeState &s) {
  for (byte tries = 0; tries < 80; tries++) {
    byte x = random(0, SN_W), y = random(0, SN_H);
    if (!sn_in_box(x, y) && !sn_on_body(s, x, y, 0)) { s.ax = x; s.ay = y; return; }
  }
  for (byte y = 0; y < SN_H; y++)                       // noodgreep: eerste vrije plek
    for (byte x = 0; x < SN_W; x++)
      if (!sn_in_box(x, y) && !sn_on_body(s, x, y, 0)) { s.ax = x; s.ay = y; return; }
}

static void sn_reset(SnakeState &s) {
  s.len = SN_MIN;
  s.dir = 0;
  s.apple = 1;
  for (byte i = 0; i < s.len; i++) { s.x[i] = 12 - i; s.y[i] = 1; }
  sn_place_apple(s);
}

// de tijd als punten in 'img' (een bit per punt, bit 0 = bovenste rij); uu:mm met 2 punten ruimte
static byte sn_build_time(uint16_t *img) {
  get_time();
  memset(img, 0, SN_W * 2);
  byte hours = rtc[2] % 24;
  if (ampm) {
    if (hours > 12) hours -= 12;
    if (hours < 1) hours = 12;
  }
  static const byte xs[4] = { 13, 18, 26, 31 };
  byte digit[4] = { (byte)(hours / 10), (byte)(hours % 10), (byte)(rtc[1] / 10), (byte)(rtc[1] % 10) };
  for (byte n = 0; n < 4; n++) {
    if (n == 0 && ampm && hours < 10) continue;                // geen voorloopnul
    for (byte col = 0; col < 3; col++) {
      byte dots = pgm_read_byte_near(&mytinyfont[digit[n] + 31][col]);
      for (byte row = 0; row < 5; row++)
        if (dots & (16 >> row)) img[xs[n] + col] |= 1 << (5 + row);
    }
  }
  img[23] |= (1 << 6) | (1 << 8);                              // dubbele punt staat stil
  return rtc[1];
}

// Een stap van de slang. buf = werkgeheugen voor de padzoeker (mag NULL zijn: dan alleen kijken
// welke buur het dichtst bij het appeltje ligt).
static void sn_step(SnakeState &s, uint8_t *buf) {
  uint16_t *q = (uint16_t *)buf;
  uint8_t *dist = buf ? buf + SN_CELLS * 2 : NULL;
  if (dist) {
    memset(dist, 255, SN_CELLS);
    for (byte y = SN_BY0; y <= SN_BY1; y++)
      for (byte x = SN_BX0; x <= SN_BX1; x++) dist[y * SN_W + x] = 254;
    for (byte i = 0; i + 1 < s.len; i++) dist[s.y[i] * SN_W + s.x[i]] = 254;   // staart komt vrij
    uint16_t head = 0, tail = 0;
    dist[s.ay * SN_W + s.ax] = 0;
    q[tail++] = s.ay * SN_W + s.ax;
    while (head < tail) {
      uint16_t c = q[head++];
      byte cx = c % SN_W, cy = c / SN_W;
      for (byte d = 0; d < 4; d++) {
        int nx = cx + SN_DX[d], ny = cy + SN_DY[d];
        if (nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H) continue;
        uint16_t n = ny * SN_W + nx;
        if (dist[n] != 255) continue;
        dist[n] = dist[c] + 1 > 253 ? 253 : dist[c] + 1;
        q[tail++] = n;
      }
    }
  }
  // de beste buur van de kop: kortste weg naar het appeltje, bij gelijk liefst rechtdoor
  int best = -1, bestCost = 1000, wander = -1;
  byte order[4] = { s.dir, (byte)((s.dir + 1) & 3), (byte)((s.dir + 3) & 3), (byte)((s.dir + 2) & 3) };
  if (random(0, 2)) { byte t = order[1]; order[1] = order[2]; order[2] = t; }
  for (byte k = 0; k < 4; k++) {
    byte d = order[k];
    int nx = s.x[0] + SN_DX[d], ny = s.y[0] + SN_DY[d];
    if (nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H) continue;
    if (sn_in_box(nx, ny) || sn_on_body(s, nx, ny, 1)) continue;
    if (wander < 0) wander = d;
    int cost = dist ? dist[ny * SN_W + nx] : abs(nx - (int)s.ax) + abs(ny - (int)s.ay);
    if (cost == 255) continue;
    if (cost < bestCost) { bestCost = cost; best = d; }
  }
  if (best < 0) best = wander;
  if (best < 0) { sn_reset(s); return; }                     // vast: opnieuw beginnen
  s.dir = best;
  byte nx = s.x[0] + SN_DX[best], ny = s.y[0] + SN_DY[best];
  bool eat = (nx == s.ax && ny == s.ay);
  byte newLen = s.len + (eat && s.len < SN_MAX ? 1 : 0);
  for (byte i = newLen - 1; i > 0; i--) { s.x[i] = s.x[i - 1]; s.y[i] = s.y[i - 1]; }
  s.x[0] = nx; s.y[0] = ny;
  s.len = newLen;
  if (eat) sn_place_apple(s);
}

// Drie seconden voor de nieuwe minuut gaat de slang af: hij zoekt de kortste weg naar zijn eigen lijf en
// loopt er tegenaan. Geeft 0 = een stap gezet, 1 = tegen zichzelf aangelopen, 2 = geen weg gevonden.
static byte sn_home(SnakeState &s, uint8_t *buf) {
  if (!buf || s.len < 3) return 2;
  uint16_t *q = (uint16_t *)buf;
  uint8_t *dist = buf + SN_CELLS * 2;
  memset(dist, 255, SN_CELLS);
  for (byte y = SN_BY0; y <= SN_BY1; y++)
    for (byte x = SN_BX0; x <= SN_BX1; x++) dist[y * SN_W + x] = 254;
  uint16_t head = 0, tail = 0;
  for (byte i = 2; i < s.len; i++) {                         // het lijf (zonder kop en nek) is het doel
    uint16_t c = s.y[i] * SN_W + s.x[i];
    dist[c] = 0;
    q[tail++] = c;
  }
  dist[s.y[0] * SN_W + s.x[0]] = 254;
  dist[s.y[1] * SN_W + s.x[1]] = 254;
  while (head < tail) {
    uint16_t c = q[head++];
    byte cx = c % SN_W, cy = c / SN_W;
    for (byte d = 0; d < 4; d++) {
      int nx = cx + SN_DX[d], ny = cy + SN_DY[d];
      if (nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H) continue;
      uint16_t n = ny * SN_W + nx;
      if (dist[n] != 255) continue;
      dist[n] = dist[c] + 1 > 253 ? 253 : dist[c] + 1;
      q[tail++] = n;
    }
  }
  int best = -1, bestCost = 1000;
  for (byte d = 0; d < 4; d++) {
    int nx = s.x[0] + SN_DX[d], ny = s.y[0] + SN_DY[d];
    if (nx < 0 || ny < 0 || nx >= SN_W || ny >= SN_H) continue;
    int cost = dist[ny * SN_W + nx];
    if (cost >= 254) continue;
    if (cost < bestCost) { bestCost = cost; best = d; }
  }
  if (best < 0) return 2;
  s.dir = best;
  if (bestCost == 0) return 1;                               // botsing met het eigen lijf
  byte nx = s.x[0] + SN_DX[best], ny = s.y[0] + SN_DY[best];
  for (byte i = s.len - 1; i > 0; i--) { s.x[i] = s.x[i - 1]; s.y[i] = s.y[i - 1]; }
  s.x[0] = nx; s.y[0] = ny;
  return 0;
}

static void sn_flush(const uint16_t *timeImg, uint16_t *shown, const SnakeState &s, bool hide) {
  static uint16_t img[SN_W];
  for (byte x = 0; x < SN_W; x++) img[x] = timeImg[x];
  if (!hide) {
    for (byte i = 0; i < s.len; i++) img[s.x[i]] |= 1 << s.y[i];
    if (s.apple) img[s.ax] |= 1 << s.ay;
  }
  for (byte x = 0; x < SN_W; x++) {
    uint16_t diff = img[x] ^ shown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img[x] >> y) & 1);
    shown[x] = img[x];
  }
}

static void snake_run(uint8_t *buf) {
  cls();
  set_next_date();
  static uint16_t timeImg[SN_W], shown[SN_W];
  memset(shown, 0, sizeof(shown));
  static SnakeState s;
  sn_reset(s);
  byte mins = sn_build_time(timeImg);
  bool hide = false;
  sn_flush(timeImg, shown, s, hide);
  unsigned long last = millis(), gameStart = millis(), blinkAt = 0;
  // 0 = spelen, 1 = drie seconden voor de nieuwe minuut: op weg naar het eigen lijf,
  // 2 = tegen zichzelf aangelopen: de slang knippert tot de nieuwe minuut begint
  byte phase = 0, homingSteps = 0;
  bool minuteDue = false;

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) {                                   // scherm is gewist: alles opnieuw tekenen
      memset(shown, 0, sizeof(shown));
      mins = sn_build_time(timeImg);
      sn_flush(timeImg, shown, s, hide);
    }
    bool dirty = false;
    if (mins != rtc[1]) { mins = sn_build_time(timeImg); dirty = true; minuteDue = true; }
    unsigned long now = millis();
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_active()));
    if (moves) {
      if (minuteDue) {                                         // nieuwe minuut: nieuw spel met een korte slang
        minuteDue = false;
        sn_reset(s);
        phase = 0;
        hide = false;
        gameStart = now;
        dirty = true;
      }
      if (phase == 0 && rtc[0] >= 57 && now - gameStart >= 8000) { phase = 1; homingSteps = 0; }
      if (phase == 2) {
        if (now - blinkAt >= 250) { blinkAt = now; hide = !hide; dirty = true; }
      } else if (now - last >= (phase == 0 ? SN_STEP_MS : 70)) {
        last = now;
        dirty = true;
        if (phase == 0) {
          sn_step(s, buf);
        } else {
          byte r = sn_home(s, buf);
          if (r != 0 || ++homingSteps > 60) { phase = 2; blinkAt = now; hide = true; }
        }
      }
    }
    if (dirty) sn_flush(timeImg, shown, s, hide);
    delay(1);
  }
  fade_down();
}

void snake() {
  uint8_t *buf = (uint8_t *)malloc(SN_CELLS * 3);              // werkgeheugen van de padzoeker
  snake_run(buf);                                              // bij NULL zoekt de slang gewoon de dichtstbijzijnde buur
  free(buf);
}
