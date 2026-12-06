// Nieuwjaarsmelding: vuurwerk (raketten die uit elkaar knallen) en daarna een lopende tekst
// "GELUKKIG NIEUWJAAR <jaar>". Begint precies op 1 januari 00:00 (ongeveer 40 s) en daarna
// elk heel uur op 1 januari (ongeveer 30 s). Aan/uit via de webpagina en Home Assistant.

#define NY_FRAME_MS    45
#define NY_RK           3          // gelijktijdige raketten
#define NY_SP           6          // vonkjes op de achtergrond bij de tekst
#define NY_SCROLL_PXS  30          // scrolsnelheid in punten per seconde

// 16 richtingen van de explosie, in halve punten per stap
static const int8_t NY_VX[16] PROGMEM = {  2, -2,  0,  0,  1,  1, -1, -1,  2,  2, -2, -2,  1,  1, -1, -1 };
static const int8_t NY_VY[16] PROGMEM = {  0,  0,  2, -2,  1, -1,  1, -1,  1, -1,  1, -1,  2, -2,  2, -2 };

static byte ny_tinyidx(char c) {
  if (c >= 'A' && c <= 'Z') return c & 0x1F;
  if (c >= '0' && c <= '9') return (c - '0') + 31;
  return 0;
}

static void ny_flush(const uint16_t *img, uint16_t *shown) {
  for (byte x = 0; x < 48; x++) {
    uint16_t diff = img[x] ^ shown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img[x] >> y) & 1);
    shown[x] = img[x];
  }
}

static inline void ny_dot(uint16_t *img, int x, int y) {
  if (x >= 0 && x < 48 && y >= 0 && y < 16) img[x] |= 1 << y;
}

// big: het grote feest van middernacht (langer vuurwerk), anders de korte versie van elk uur
void ny_show(bool big) {
  cls();
  static uint16_t img[48], shown[48];
  memset(shown, 0, sizeof(shown));
  int8_t rx[NY_RK], ry[NY_RK], rt[NY_RK];
  byte rs[NY_RK], ra[NY_RK];                      // 0 = vrij, 1 = stijgt, 2 = explodeert
  for (byte i = 0; i < NY_RK; i++) rs[i] = 0;
  int8_t sx[NY_SP], sy[NY_SP];
  byte sl[NY_SP];
  for (byte i = 0; i < NY_SP; i++) sl[i] = 0;

  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  char txt[40];
  snprintf(txt, sizeof(txt), "GELUKKIG NIEUWJAAR %d", lt.tm_year + 1900 + (lt.tm_mon == 0 ? 0 : 1));
  int textCols = (int)strlen(txt) * 4;
  unsigned long fireMs = big ? 20000UL : 10000UL;
  int passes = 4;
  unsigned long textMs = (unsigned long)passes * (48 + textCols) * 1000UL / NY_SCROLL_PXS;

  unsigned long start = millis(), last = 0;
  Serial.printf("nieuwjaar: start %s %02d:%02d:%02d\n", big ? "groot" : "kort", lt.tm_hour, lt.tm_min, lt.tm_sec);
  byte frame = 0;
  while (true) {
    get_time();
    unsigned long el = millis() - start;
    if (el >= fireMs + textMs) { Serial.printf("nieuwjaar: einde na %lu ms\n", el); break; }
    if (notifyPending) { cls(); return; }
    if (buttons_now()) { wait_buttons_released(); cls(); return; }
    if (millis() - last < NY_FRAME_MS) { delay(1); continue; }
    last = millis();
    frame++;
    memset(img, 0, sizeof(img));

    if (el < fireMs) {
      // nieuwe raket: minder vaak vlak voor het einde van het vuurwerk, zodat alles is uitgedoofd
      byte active = 0;
      for (byte i = 0; i < NY_RK; i++) if (rs[i]) active++;
      if (el + 1500 < fireMs && active < NY_RK && (active == 0 || random(0, 100) < 9)) {
        for (byte i = 0; i < NY_RK; i++)
          if (!rs[i]) { rx[i] = random(5, 43); ry[i] = 15; rt[i] = random(3, 8); rs[i] = 1; ra[i] = 0; break; }
      }
      for (byte i = 0; i < NY_RK; i++) {
        if (rs[i] == 1) {
          ny_dot(img, rx[i], ry[i]);
          ny_dot(img, rx[i], ry[i] + 1);
          if (frame % 2 == 0) { ry[i]--; }
          if (ry[i] <= rt[i]) { rs[i] = 2; ra[i] = 0; }
        } else if (rs[i] == 2) {
          byte age = ra[i] / 2 + 1;                // elke 2 beeldjes een stapje groter
          if (age > 6) { rs[i] = 0; continue; }
          for (byte k = 0; k < 16; k++) {
            if (age >= 5 && (k & 1)) continue;     // aan het eind dunt de explosie uit
            if (age == 6 && (k & 2)) continue;
            int px = rx[i] + (int)(int8_t)pgm_read_byte(&NY_VX[k]) * age / 2;
            int py = ry[i] + (int)(int8_t)pgm_read_byte(&NY_VY[k]) * age / 2 + (age > 3 ? (age - 3) * (age - 3) / 2 : 0);
            ny_dot(img, px, py);
          }
          ny_dot(img, rx[i], ry[i]);               // middelpunt flitst even
          ra[i]++;
        }
      }
    } else {
      // lopende tekst (kleine letters, 3x5) in het midden, vonkjes boven en onder
      unsigned long off = (el - fireMs) * NY_SCROLL_PXS / 1000UL;
      off %= (unsigned long)(48 + textCols);
      for (byte x = 0; x < 48; x++) {
        long c = (long)x - 48 + (long)off;
        if (c < 0 || c >= textCols) continue;
        byte sub = c % 4;
        if (sub > 2) continue;
        byte dots = pgm_read_byte_near(&mytinyfont[ny_tinyidx(txt[c / 4])][sub]);
        for (byte row = 0; row < 5; row++)
          if (dots & (16 >> row)) img[x] |= 1 << (6 + row);
      }
      for (byte i = 0; i < NY_SP; i++) {
        if (sl[i]) {
          sl[i]--;
          ny_dot(img, sx[i], sy[i]);
          if (sl[i] >= 2) { ny_dot(img, sx[i] - 1, sy[i]); ny_dot(img, sx[i] + 1, sy[i]); ny_dot(img, sx[i], sy[i] - 1); ny_dot(img, sx[i], sy[i] + 1); }
        } else if (random(0, 100) < 7) {
          sx[i] = random(1, 47);
          static const int8_t ROWS[4] = { 1, 2, 13, 14 };
          sy[i] = ROWS[random(0, 4)];
          sl[i] = 4;
        }
      }
    }
    ny_flush(img, shown);
  }
  cls();
}

// Op tijd? Precies op 1 januari 00:00 het grote feest, daarna elk heel uur de korte versie.
bool ny_run() {
  static long lastStamp = -1;
  if (ex.nyOff || !time_valid()) return false;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  if (lt.tm_mon != 0 || lt.tm_mday != 1 || lt.tm_min != 0 || lt.tm_sec >= 15) return false;
  long stamp = (long)lt.tm_year * 24 + lt.tm_hour;
  if (stamp == lastStamp) return false;
  lastStamp = stamp;
  ny_show(lt.tm_hour == 0);
  return true;
}
