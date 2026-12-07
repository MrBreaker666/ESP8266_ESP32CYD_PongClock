// Tetris-modus (bestand blokken.ino): een zelfspelend Tetris-veldje links (22 breed, 16 hoog) en de tijd rechts in de
// 5x7-cijfers. Een eenvoudige "computerspeler" kiest voor elk vallend blokje de beste plek (weinig gaten,
// laag, gladde rand), draait en schuift het blokje erheen en laat het vallen. Volle rijen knipperen
// en verdwijnen. Af en toe kiest hij bewust een mindere plek.
// Elke minuut is een spel dat op de echte Tetris-manier eindigt. Het veld staat in een kader (lijn links, rechts en
// onderaan). Vanaf seconde 12 stapelt de computer zonder rijen te sluiten (kolom 0 blijft open) en regelt het
// tempo zo bij dat de stapel in het midden aan het eind van de minuut de bovenrand haalt. Past een nieuw blokje niet
// meer in het veld (top-out, meestal rond seconde 56-58), dan is het game over: het veld knippert 3x en blijft staan
// tot de nieuwe minuut. Daar verschijnt de nieuwe tijd, ruimt het veld van boven naar beneden op en begint een nieuw spel.
// Alleen het bewegende blokje en de rijen die verdwijnen veranderen; de tijd knippert niet.
// Beweegt alleen als de icoontjes mogen bewegen ("Icoontjes bewegen"); de tijd klopt altijd.

#define BK_W          20         // speelveld 20 x 15, in een kader: lijn links (x=0), rechts (x=21) en onderaan (rij 15)
#define BK_H          15         // het veld zelf staat op x=1..20, rij 0..14 (BK_OX = 1); kolom 22 blijft leeg
#define BK_OX          1
#define BK_TICK_MS    45         // schuiven en draaien
#define BK_FALL_TICKS  5         // elke 5e tik zakt het blokje een rij (dus 225 ms: rustig tempo, de stapel blijft laag)
#define BK_FLASH_MS   90
#define BK_WIPE_MS    55
#define BK_DOOM_SEC   12         // vanaf deze seconde stapelt hij zonder rijen te sluiten (open kolom links), naar het game over toe
#define BK_SAFE_SEC   56         // tot deze seconde blijft de stapel in het midden onder de rand; daarna omhoog: game over
#define BK_SLOPPY     40         // 1 op 40 keer een willekeurige (geldige) plek in plaats van de beste

// de zeven blokjes in een vak van 4x4: bit (rij * 4 + kolom), kolom 0 is links
static const uint16_t BK_BASE[7] PROGMEM = { 0x00F0, 0x0660, 0x0072, 0x0036, 0x0063, 0x0071, 0x0074 };   // I O T S Z J L

static uint32_t bkRows[BK_H];                   // bit x = vakje x bezet
static byte bkShape, bkRot, bkNextShape;
static int8_t bkX, bkY;
static byte bkTRot; static int8_t bkTX;
static byte bkState;                            // 0 = valt, 1 = rijen knipperen, 2 = opruimen, 3 = game over (staat stil)
static byte bkMins;
static uint16_t bkFlashRows;
static byte bkFlashCnt, bkWipeRow, bkOverCnt, bkStuck;
static byte bkC0;
static bool bkDoom, bkOverShow;
static unsigned long bkTimer;
static byte bkTick;
static uint16_t bkTimeImg[48], bkShown[48];

static uint16_t bk_mask(byte shape, byte rot) {
  uint16_t m = pgm_read_word_near(&BK_BASE[shape]);
  for (byte r = 0; r < (rot & 3); r++) {
    uint16_t n = 0;
    for (byte y = 0; y < 4; y++)
      for (byte x = 0; x < 4; x++)
        if (m & (1 << ((3 - x) * 4 + y))) n |= 1 << (y * 4 + x);   // kwartslag rechtsom
    m = n;
  }
  return m;
}

// botst het blokje (vorm in 'm', linksboven op x,y) tegen de rand of tegen bezette vakjes? Boven het veld mag.
static bool bk_hit(const uint32_t *rows, uint16_t m, int x, int y) {
  for (byte r = 0; r < 4; r++)
    for (byte c = 0; c < 4; c++) {
      if (!(m & (1 << (r * 4 + c)))) continue;
      int px = x + c, py = y + r;
      if (px < 0 || px >= BK_W || py >= BK_H) return true;
      if (py >= 0 && (rows[py] & (1UL << px))) return true;
    }
  return false;
}

static bool bk_lock(uint32_t *rows, uint16_t m, int x, int y) {      // false = (deels) boven het veld vergrendeld
  bool ok = true;
  for (byte r = 0; r < 4; r++)
    for (byte c = 0; c < 4; c++)
      if (m & (1 << (r * 4 + c))) {
        int py = y + r;
        if (py < 0) { ok = false; continue; }
        rows[py] |= 1UL << (x + c);
      }
  return ok;
}

static uint16_t bk_full_rows(const uint32_t *rows) {
  uint16_t f = 0;
  const uint32_t full = (1UL << BK_W) - 1;
  for (byte y = 0; y < BK_H; y++) if ((rows[y] & full) == full) f |= 1 << y;
  return f;
}

static void bk_remove_rows(uint32_t *rows, uint16_t f) {
  int dst = BK_H - 1;
  for (int y = BK_H - 1; y >= 0; y--) {
    if (f & (1 << y)) continue;
    rows[dst--] = rows[y];
  }
  while (dst >= 0) rows[dst--] = 0;
}

static byte bk_height(const uint32_t *rows) {          // aantal rijen vanaf de bovenste bezette rij tot de onderkant
  for (byte y = 0; y < BK_H; y++) if (rows[y]) return BK_H - y;
  return 0;
}

// waarde van een stand na het neerzetten: hoe hoger hoe beter (gaten, hoogte, ruwe rand tellen negatief)
static long bk_score(const uint32_t *rows, byte lines) {
  byte top[BK_W];
  long holes = 0, agg = 0, bump = 0;
  for (byte x = 0; x < BK_W; x++) {
    top[x] = BK_H;
    for (byte y = 0; y < BK_H; y++) if (rows[y] & (1UL << x)) { top[x] = y; break; }
    agg += BK_H - top[x];
    for (byte y = top[x]; y < BK_H; y++) if (!(rows[y] & (1UL << x))) holes++;
  }
  for (byte x = 0; x + 1 < BK_W; x++) bump += abs((int)top[x] - (int)top[x + 1]);
  return -400L * agg + 900L * lines - 900L * holes - 220L * bump + random(0, 160);   // beetje ruis: niet steeds links beginnen
}

// hoogte (in rijen) van de stapel in het midden: daar beginnen de blokjes, dus daar valt het game over
static byte bk_cheight(const uint32_t *rows) {
  byte h = 0;
  for (byte x = BK_W / 2 - 4; x < BK_W / 2 + 4; x++)
    for (byte y = 0; y < BK_H; y++)
      if (rows[y] & (1UL << x)) { if (BK_H - y > h) h = BK_H - y; break; }
  return h;
}

// tijdschema naar het game over: gewenste hoogte van de stapel in het midden (0 = nog gewoon spelen). Gelijkmatig
// stijgend: aan het eind (BK_SAFE_SEC) staat hij op de bovenrand en past een nieuw blokje niet meer.
static byte bk_target() {
  if (!bkDoom) return 0;
  int t = rtc[0];
  if (t >= BK_SAFE_SEC) return BK_H + 1;                     // de laatste seconden: naar boven, game over
  if (t < BK_DOOM_SEC) t = BK_DOOM_SEC;
  long n = t - BK_DOOM_SEC, d = BK_SAFE_SEC - BK_DOOM_SEC;
  long end = BK_H - 3;                                       // tot net onder de rand
  return bkC0 + ((end - (long)bkC0) * n) / d;
}

// beste (rot, x) voor vorm 'shape'; geeft false als er geen enkele geldige plek is
static bool bk_plan(byte shape, byte &bestRot, int8_t &bestX) {
  bool found = false;
  long bestScore = -2147483647L;
  byte nValid = 0;
  byte sRot = 0; int8_t sX = 0;
  bool sloppy = (random(0, BK_SLOPPY) == 0);
  bool doom = bkDoom;
  byte hNow = bk_height(bkRows);
  for (byte rot = 0; rot < 4; rot++) {
    uint16_t m = bk_mask(shape, rot);
    for (int x = -2; x < BK_W; x++) {
      if (bk_hit(bkRows, m, x, -1)) continue;
      if (doom && x <= 0 && x > -4 && (m & (0x1111 << (-x)))) continue;   // kolom 0 blijft open: er sluiten geen rijen meer
      int y = -1;
      while (!bk_hit(bkRows, m, x, y + 1)) y++;
      uint32_t tmp[BK_H];
      memcpy(tmp, bkRows, sizeof(tmp));
      if (!bk_lock(tmp, m, x, y)) continue;
      uint16_t f = bk_full_rows(tmp);
      byte lines = 0;
      for (byte i = 0; i < BK_H; i++) if (f & (1 << i)) lines++;
      bk_remove_rows(tmp, f);
      long s;
      if (doom) {                                           // naar het game over: gewoon netjes stapelen, maar rijen sluiten kan niet
        s = bk_score(tmp, 0) - 3L * abs(2 * x + 3 - BK_W) + random(0, 160);
        byte ch = 0;                                        // hoogte in het midden (waar de blokjes beginnen)
        for (byte cx = BK_W / 2 - 5; cx < BK_W / 2 + 5; cx++)
          for (byte cy = 0; cy < BK_H; cy++) if (tmp[cy] & (1UL << cx)) { if (BK_H - cy > ch) ch = BK_H - cy; break; }
        if (rtc[0] < BK_SAFE_SEC) { if (ch > BK_H - 3) s -= 20000L; }      // nog niet af: het midden niet te hoog
        else s += 300L * ch - 40L * abs(2 * x + 3 - BK_W);                 // laatste seconden: zo hoog mogelijk in het midden
      } else s = bk_score(tmp, lines);
      if (!found || s > bestScore) { bestScore = s; bestRot = rot; bestX = x; found = true; }
      nValid++;                                           // willekeurige keuze (reservoir) voor de "slordige" zet
      if (random(0, nValid) == 0) { sRot = rot; sX = x; }
    }
  }
  if (found && sloppy && !bkDoom && hNow < 5) { bestRot = sRot; bestX = sX; }
  return found;
}

static void bk_game_over(unsigned long now, bool showPiece) {
  bkState = 3; bkTimer = now; bkOverCnt = 0; bkOverShow = showPiece;
}

static void bk_spawn() {
  bkShape = bkNextShape;
  bkNextShape = random(0, 7);
  bkRot = 0; bkX = (BK_W - 4) / 2; bkY = -1; bkStuck = 0;
  if (!bk_plan(bkShape, bkTRot, bkTX) || bk_hit(bkRows, bk_mask(bkShape, bkRot), bkX, bkY)) {
    bk_game_over(millis(), true);                           // het blokje past niet meer: top-out
    return;
  }
  bkState = 0;
}

static void bk_new_game() {
  memset(bkRows, 0, sizeof(bkRows));
  bkNextShape = random(0, 7);
  bkTick = 0; bkDoom = false; bkOverShow = false;
  bk_spawn();
}

// de tijd (uu:mm) als punten in bkTimeImg: rechts van het speelveld, 5x7-cijfers
static void bk_build_time() {
  get_time();
  memset(bkTimeImg, 0, sizeof(bkTimeImg));
  byte hours = rtc[2] % 24;
  if (ampm) { if (hours > 12) hours -= 12; if (hours < 1) hours = 12; }
  static const byte xs[4] = { 23, 29, 37, 43 };
  const byte y0 = 4;
  byte digit[4] = { (byte)(hours / 10), (byte)(hours % 10), (byte)(rtc[1] / 10), (byte)(rtc[1] % 10) };
  for (byte n = 0; n < 4; n++) {
    if (n == 0 && ampm && hours < 10) continue;
    for (byte col = 0; col < 5; col++) {
      byte dots = pgm_read_byte_near(&myfont[digit[n] + 31][col]);
      for (byte row = 0; row < 7; row++)
        if (dots & (64 >> row)) bkTimeImg[xs[n] + col] |= 1 << (y0 + row);
    }
  }
  bkTimeImg[35] |= (1 << (y0 + 2)) | (1 << (y0 + 4));
}

static void bk_flush(bool showPiece) {
  static uint16_t img[48];
  memcpy(img, bkTimeImg, sizeof(img));
  uint32_t rows[BK_H];
  memcpy(rows, bkRows, sizeof(rows));
  if (showPiece && (bkState == 0 || (bkState == 3 && bkOverShow))) bk_lock(rows, bk_mask(bkShape, bkRot), bkX, bkY);
  bool hideFlash = (bkState == 1) && (bkFlashCnt & 1);
  bool hideAll = (bkState == 3) && bkOverCnt < 6 && (bkOverCnt & 1);          // game over: veld knippert 3x
  for (byte y = 0; y < BK_H; y++) {
    if (hideAll || (hideFlash && (bkFlashRows & (1 << y)))) continue;
    for (byte x = 0; x < BK_W; x++)
      if (rows[y] & (1UL << x)) img[x + BK_OX] |= 1 << y;
  }
  img[0] = 0xFFFF; img[BK_W + 1] = 0xFFFF;                // kader: links, rechts en onderaan
  for (byte x = 0; x < BK_W + 2; x++) img[x] |= 1 << 15;
  for (byte x = 0; x < 48; x++) {
    uint16_t diff = img[x] ^ bkShown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img[x] >> y) & 1);
    bkShown[x] = img[x];
  }
}

// een tik van het spel (alleen aangeroepen als het mag bewegen)
static void bk_step(unsigned long now) {
  if (bkState == 1) {                                      // rijen knipperen, daarna weg
    if (now - bkTimer < BK_FLASH_MS) return;
    bkTimer = now;
    if (++bkFlashCnt >= 6) {
      bk_remove_rows(bkRows, bkFlashRows);
      bkFlashRows = 0;
      bk_spawn();
    }
    return;
  }
  if (bkState == 2) {                                      // opruimen: rij voor rij van boven naar beneden
    if (now - bkTimer < BK_WIPE_MS) return;
    bkTimer = now;
    if (bkWipeRow < BK_H) bkRows[bkWipeRow++] = 0;
    else bk_new_game();
    return;
  }
  if (bkState == 3) {                                      // game over: 3x knipperen, daarna stilstaan tot de nieuwe minuut
    if (bkOverCnt < 6 && now - bkTimer >= 2 * BK_FLASH_MS) { bkTimer = now; bkOverCnt++; }
    return;
  }
  byte tgC = bk_target();
  int ahead = tgC ? (int)bk_cheight(bkRows) - (int)tgC : 0;     // > 0: voor op schema, < 0: achter
  if (now - bkTimer < ((tgC && ahead < -1) ? BK_TICK_MS * 2 / 3 : BK_TICK_MS)) return;   // achter op schema: sneller schuiven
  bkTimer = now;
  uint16_t m = bk_mask(bkShape, bkRot);
  bool aligned = (bkRot == bkTRot && bkX == bkTX);
  if (bkRot != bkTRot) {                                   // eerst draaien
    uint16_t m2 = bk_mask(bkShape, (bkRot + 1) & 3);
    if (!bk_hit(bkRows, m2, bkX, bkY)) { bkRot = (bkRot + 1) & 3; m = m2; }
  }
  if (bkRot == bkTRot && bkX != bkTX) {                    // dan schuiven
    int8_t nx = bkX + (bkTX > bkX ? 1 : -1);
    if (!bk_hit(bkRows, m, nx, bkY)) bkX = nx;
  }
  aligned = (bkRot == bkTRot && bkX == bkTX);
  byte fall = BK_FALL_TICKS;                                // het tempo volgt het schema naar het game over
  if (tgC) fall = (ahead < -2) ? 1 : (ahead < 0) ? 2 : (ahead <= 1) ? 3 : 7;
  if (++bkTick < fall) return;
  bkTick = 0;
  if (!aligned && bkY >= 2 && ++bkStuck < 8) return;       // wachten tot hij goed staat (geblokkeerd: dan valt hij door)
  if (!bk_hit(bkRows, m, bkX, bkY + 1)) { bkY++; return; }
  // geland
  if (!bk_lock(bkRows, m, bkX, bkY)) { bk_game_over(now, false); return; }      // (deels) boven het veld vergrendeld
  bkFlashRows = bk_full_rows(bkRows);
  if (bkFlashRows) { bkState = 1; bkFlashCnt = 0; bkTimer = now; return; }
  bk_spawn();
}

// elke ronde van de hoofdlus: minuutwissel, seconde 57 en een stap van het spel
static void bk_tick(unsigned long now, bool moves) {
  if (bkMins != rtc[1]) {
    bkMins = rtc[1];
    bk_build_time();
    if (moves && bkState != 2) { bkState = 2; bkWipeRow = 0; bkTimer = now; bkDoom = false; bkOverShow = false; }   // nieuwe minuut: opruimen
  }
  if (moves) {
    if (!bkDoom && rtc[0] >= BK_DOOM_SEC && bkState != 2 && rtc[0] < 60) { bkDoom = true; bkC0 = bk_cheight(bkRows); }
    bk_step(now);
  } else bkTimer = now;
}

void blokken() {
  cls();
  set_next_date();
  memset(bkShown, 0, sizeof(bkShown));
  bk_build_time();
  bk_new_game();
  bkMins = rtc[1];
  bk_flush(true);

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    bool redraw = false;
    if (check_show_date()) { memset(bkShown, 0, sizeof(bkShown)); bk_build_time(); redraw = true; }
    unsigned long now = millis();
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_active()));
    byte before = bkMins;
    bk_tick(now, moves);
    if (moves || redraw || before != bkMins) bk_flush(true);
    delay(2);
  }
}
