// Hardwareknoppen (alleen CYD, v15.92): 14 knoppen op een MCP23017 (I2C-uitbreiding met 16 pinnen), voor een
// handzame afstandsbediening: pijltjes, OK, terug, volume omhoog/omlaag en F1 tot F6.
//
// - De MCP23017 zit op dezelfde I2C-bus als de DS3231 (GPIO27 = SDA, GPIO22 = SCL). De klok zoekt hem bij het
//   opstarten op adres 0x20-0x27. Is er geen, dan gebeurt er niets (geen foutmelding, geen vertraging).
// - Knop tussen pin en GND, interne pull-ups aan. Welke knop op welke pin: HW_KEY_PINS in config.h.
// - Geen interrupt-pin: de klok leest beide poorten elke HW_POLL_MS uit en ontdendert (HW_DEBOUNCE_MS).
//
// Wat een knop doet:
// - Staat de knop in de lijst op de webpagina (bestand /hw_keys.txt), dan altijd die Home Assistant-actie,
//   op de klok en in het Home Assistant-scherm. Zelfde vorm als een knop op een knoppenpagina, met de naam van
//   de knop vooraan: "vol+ | media_player.volume_up | media_player.tv", met "|| ..." voor lang indrukken, en
//   een standaard-regel "= dienst | entiteit | {data}" voor de korte vorm "vol+ | {data}".
// - Anders, op de klok: links = knop A, rechts = knop B, OK = Home Assistant-scherm openen.
// - Anders, in het Home Assistant-scherm: pijltjes = geel kader verplaatsen, OK = indrukken (vasthouden = lang
//   indrukken), terug = een scherm terug (in het menu: terug naar de klok). Zie hd_hw() in hadash.ino.
#if BOARD_CYD

#define HW_FILE      "/hw_keys.txt"
#define HW_TEXT_MAX  3000

enum { HWE_PRESS, HWE_UP, HWE_LONG, HWE_REPEAT };     // ingedrukt, los (kort), lang vastgehouden, herhalen

static const uint8_t HW_PIN[HW_KEYS] = HW_KEY_PINS;
static uint8_t hwAddr = 0;                   // adres van de MCP23017, 0 = niet gevonden
static uint8_t hwFail = 0;                   // mislukte metingen achter elkaar
static unsigned long hwReadAt = 0, hwRawAt = 0;
static uint16_t hwRaw = 0, hwStable = 0;     // bit per knop: 1 = ingedrukt
static uint16_t hwIgnore = 0;                // pas weer meedoen na loslaten (ingedrukt toen het scherm wisselde)
static uint16_t hwLongDone = 0;
static unsigned long hwDownAt[HW_KEYS], hwRepAt[HW_KEYS];
static int8_t hwLastKey = -1;                // voor de webpagina: laatst ingedrukte knop
static unsigned long hwLastAt = 0;
static uint8_t hwQKey[8], hwQEv[8], hwQHead = 0, hwQN = 0;   // gebeurtenissen, op volgorde
static bool hwOpenedHa = false;              // Home Assistant-scherm geopend met OK: meteen het kader tonen

// acties uit de lijst
static char *hwBuf = nullptr;
static HdKey hwAct[HW_KEYS];
static bool hwHasAct[HW_KEYS];

// ---------------------------------------------------------------- MCP23017

static bool mcp_write(uint8_t a, uint8_t reg, uint8_t v) {
  Wire.beginTransmission(a);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

// registers (IOCON.BANK = 0, de standaard na aanzetten): IODIRA/B 0x00/0x01, IPOLA/B 0x02/0x03,
// GPPUA/B 0x0C/0x0D, GPIOA/B 0x12/0x13
static bool hw_probe() {
  hwAddr = 0;
  for (uint8_t a = 0x20; a <= 0x27; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() != 0) continue;
    if (mcp_write(a, 0x00, 0xFF) && mcp_write(a, 0x01, 0xFF) &&       // alles ingang
        mcp_write(a, 0x02, 0x00) && mcp_write(a, 0x03, 0x00) &&       // niet omkeren
        mcp_write(a, 0x0C, 0xFF) && mcp_write(a, 0x0D, 0xFF)) {       // pull-ups aan
      hwAddr = a;
      break;
    }
  }
  hwRaw = hwStable = hwIgnore = hwLongDone = 0;
  hwFail = 0;
  Serial.printf("knoppen: MCP23017 %s (0x%02X)\n", hwAddr ? "gevonden" : "niet gevonden", hwAddr);
  return hwAddr != 0;
}

static bool hw_read(uint16_t &bits) {
  Wire.beginTransmission(hwAddr);
  Wire.write(0x12);                                            // GPIOA, daarna GPIOB
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)hwAddr, 2) != 2) return false;
  uint16_t g = Wire.read();
  g |= (uint16_t)Wire.read() << 8;
  g = ~g;                                                      // laag = ingedrukt
  bits = 0;
  for (byte k = 0; k < HW_KEYS; k++) if (HW_PIN[k] < 16 && (g >> HW_PIN[k]) & 1) bits |= 1 << k;
  return true;
}

// ---------------------------------------------------------------- gebeurtenissen

static void hw_push(uint8_t k, uint8_t ev) {
  if (hwIgnore & (1 << k)) return;
  if (ev == HWE_REPEAT)                                        // geen stapel herhalingen als de klok even bezig is
    for (byte i = 0; i < hwQN; i++) { byte j = (hwQHead + i) % 8; if (hwQKey[j] == k && hwQEv[j] == HWE_REPEAT) return; }
  if (hwQN >= 8) return;
  byte j = (hwQHead + hwQN++) % 8;
  hwQKey[j] = k; hwQEv[j] = ev;
}

static bool hw_next(uint8_t &k, uint8_t &ev) {
  if (!hwQN) return false;
  k = hwQKey[hwQHead]; ev = hwQEv[hwQHead];
  hwQHead = (hwQHead + 1) % 8; hwQN--;
  return true;
}

// herhalen bij vasthouden: pijltjes en volume (niet bij een knop met een actie voor lang indrukken)
static bool hw_repeats(uint8_t k) {
  if (hwHasAct[k] && hwAct[k].hsvc) return false;
  return k <= HW_RIGHT || k == HW_VOLUP || k == HW_VOLDOWN;
}

// knoppen uitlezen (hooguit elke HW_POLL_MS) en gebeurtenissen maken. Alleen vanuit de hoofdlus (I2C).
static void hw_update() {
  if (!hwAddr) return;
  unsigned long now = millis();
  if (now - hwReadAt < HW_POLL_MS) return;
  hwReadAt = now;
  uint16_t b;
  if (!hw_read(b)) {
    if (++hwFail >= 50) { Serial.println(F("knoppen: MCP23017 antwoordt niet meer")); hwAddr = 0; hwStable = 0; }
    return;
  }
  hwFail = 0;
  if (b != hwRaw) { hwRaw = b; hwRawAt = now; }
  if (hwRaw != hwStable && now - hwRawAt >= HW_DEBOUNCE_MS) {
    uint16_t ch = hwRaw ^ hwStable;
    hwStable = hwRaw;
    for (byte k = 0; k < HW_KEYS; k++) {
      uint16_t bit = 1 << k;
      if (!(ch & bit)) continue;
      if (hwStable & bit) {
        hwDownAt[k] = now; hwRepAt[k] = now + HW_REPEAT_DELAY_MS; hwLongDone &= ~bit;
        hwLastKey = k; hwLastAt = now;
        Serial.printf("knoppen: %s\n", HW_KEY_NAMES[k]);
        hw_push(k, HWE_PRESS);
      } else {
        if (!(hwLongDone & bit)) hw_push(k, HWE_UP);
        hwIgnore &= ~bit;
      }
    }
  }
  for (byte k = 0; k < HW_KEYS; k++) {                         // vastgehouden knoppen
    uint16_t bit = 1 << k;
    if (!(hwStable & bit)) continue;
    if (!(hwLongDone & bit) && now - hwDownAt[k] >= HW_LONG_MS) { hwLongDone |= bit; hw_push(k, HWE_LONG); }
    if (hw_repeats(k) && (long)(now - hwRepAt[k]) >= 0) { hwRepAt[k] = now + HW_REPEAT_MS; hw_push(k, HWE_REPEAT); }
  }
}

// alles vergeten; knoppen die nu ingedrukt zijn tellen pas weer na loslaten
void hw_flush() {
  hw_update();
  hwQN = 0;
  hwIgnore = hwStable;
}

bool hw_present() { return hwAddr != 0; }
bool hw_any_down() { hw_update(); return hwStable != 0; }

// voor de klok (Button in pongclock_esp8266.ino): links = knop A, rechts = knop B, zolang ingedrukt
byte hw_side() {
  if (!hwAddr || !hdReady) return 0;
  hw_update();
  uint16_t s = hwStable & ~hwIgnore;
  if ((s & (1 << HW_LEFT)) && !hwHasAct[HW_LEFT]) return 1;
  if ((s & (1 << HW_RIGHT)) && !hwHasAct[HW_RIGHT]) return 2;
  return 0;
}

// ---------------------------------------------------------------- lijst met acties

static void hw_parse(const String &text) {
  free(hwBuf);
  hwBuf = (char *)malloc(text.length() + 1);
  for (byte k = 0; k < HW_KEYS; k++) hwHasAct[k] = false;
  if (!hwBuf) return;
  memcpy(hwBuf, text.c_str(), text.length() + 1);
  char *def[3] = { nullptr, nullptr, nullptr };
  char *save = nullptr;
  for (char *line = strtok_r(hwBuf, "\r\n", &save); line; line = strtok_r(nullptr, "\r\n", &save)) {
    line = hd_trim(line);
    if (!*line || *line == '#' || !strncmp(line, "//", 2)) continue;   // leeg of commentaar
    if (*line == '=') {
      def[0] = def[1] = def[2] = nullptr;
      hd_split(line + 1, def, 3);
      if (def[0] && !strchr(def[0], '.')) def[0] = nullptr;
      continue;
    }
    if (*line == '>') line = hd_trim(line + 1);                // "> vol+ | ..." mag ook (zoals op een knoppenpagina)
    char name[12];
    size_t n = strcspn(line, "|");
    if (n >= sizeof(name)) continue;
    memcpy(name, line, n); name[n] = 0;
    char *nm = hd_trim(name);
    for (char *c = nm; *c; c++) *c = tolower(*c);
    char *sp;
    while ((sp = strchr(nm, ' ')) != nullptr) memmove(sp, sp + 1, strlen(sp));   // "vol +" = "vol+"
    int k = -1;
    for (byte i = 0; i < HW_KEYS; i++) if (!strcmp(nm, HW_KEY_NAMES[i])) k = i;
    if (k < 0) { Serial.printf("knoppen: onbekende knop \"%s\"\n", nm); continue; }
    HdKey key;
    if (hd_key_make(line, 0, def, key) == 1) {
      key.label = HW_KEY_NAMES[k];
      hwAct[k] = key; hwHasAct[k] = true;
    }
  }
}

String hw_text() { return hd_read_file(HW_FILE); }

bool hw_save(String &t) {
  t.replace("\r", "");
  if (t.length() > HW_TEXT_MAX) t.remove(HW_TEXT_MAX);
  bool ok = hd_write_file(HW_FILE, t);
  hw_parse(t);
  return ok;
}

void hw_erase() { if (hdFs) LittleFS.remove(HW_FILE); }

int hw_action_count() {
  int n = 0;
  for (byte k = 0; k < HW_KEYS; k++) n += hwHasAct[k];
  return n;
}

// voor de webpagina: "0x20", of leeg als er geen MCP23017 is (dan opnieuw zoeken)
const char *hw_status() {
  static char s[8];
  if (!hwAddr && hdReady) hw_probe();
  if (!hwAddr) return "";
  snprintf(s, sizeof(s), "0x%02X", hwAddr);
  return s;
}

// voor de webpagina (live): laatst ingedrukte knop, bijv. "ok (3 s geleden)"
void hw_last_text(char *b, size_t n) {
  if (!hwAddr) { strlcpy(b, "geen MCP23017", n); return; }
  if (hwLastKey < 0) { strlcpy(b, "nog geen knop ingedrukt", n); return; }
  snprintf(b, n, "%s (%lu s geleden)", HW_KEY_NAMES[hwLastKey], (millis() - hwLastAt) / 1000);
}

// bij het opstarten (na Wire.begin() in time_setup())
void hw_setup() {
  hw_parse(hd_read_file(HW_FILE));
  hw_probe();
}

// ---------------------------------------------------------------- acties

// actie uit de lijst uitvoeren. Met een actie voor lang indrukken: kort = bij loslaten, lang = na HW_LONG_MS.
// Zonder: meteen bij indrukken (en herhalen bij pijltjes en volume). Geeft de HTTP-code, of 0 als er niets gebeurde.
static int hw_do_act(uint8_t k, uint8_t ev) {
  HdKey &a = hwAct[k];
  bool hold = false;
  if (a.hsvc) {
    if (ev == HWE_LONG) hold = true;
    else if (ev != HWE_UP) return 0;
  } else if (ev != HWE_PRESS && ev != HWE_REPEAT) return 0;
  const char *svc = hold ? a.hsvc : a.svc, *ent = hold ? a.hent : a.ent;
  const char *pdata = hold ? a.hpdata : a.pdata, *data = hold ? a.hdata : a.data;
  int code = hd_call_service(svc, ent, pdata, data);
  String opts;
  return hd_option_retry(svc, ent, pdata, data, code, opts);
}

// vanuit hd_service() (op de klok, buiten het Home Assistant-scherm)
void hw_service() {
  if (!hwAddr) return;
  hw_update();
  uint8_t k, ev;
  while (hw_next(k, ev)) {
    if (hwHasAct[k]) { hw_do_act(k, ev); continue; }
    if (k == HW_OK && ev == HWE_PRESS && !touchDirect) { touchLongReq = true; hwOpenedHa = true; }
  }
}

// ---------------------------------------------------------------- Home Assistant-scherm bedienen

// De plekken waar het kader heen kan: dezelfde rechthoeken die ook een tik opvangen (hd_handle_touch()).
// OK = een tik in het midden van de plek, dus alles werkt precies zoals met de vinger.
#define HD_TARGETS_MAX 60
static HdRect hdTgt[HD_TARGETS_MAX];
static byte hdTgtN = 0;
static int hdFocus = -1;                     // gekozen plek (index in hdTgt)
static bool hdFocusOn = false;               // kader tonen (na een pijltje; weg na aanraken)
static HdRect hdFocusR;                      // waar het kader nu getekend staat
static bool hdFocusDrawn = false;
static uint32_t hdFocusSig = 0;              // welk scherm het kader hoort (anders opnieuw kiezen)
static uint32_t hdFocusGen = 0;              // hdDrawGen toen het kader getekend werd (anders is het al weg)

static bool hd_has_next() {                  // rechtsboven "1/2 >" om te bladeren
  if (hdScreen != HD_PAGE) return false;
  if (hd_keys_only(hdPages[hdPage])) { byte f, n; hd_key_chain(f, n); return n > 1; }
  return hd_screens() > 1;
}

static void hd_targets() {
  hdTgtN = 0;
  auto add = [](int x, int y, int w, int h) { if (w > 0 && hdTgtN < HD_TARGETS_MAX) hdTgt[hdTgtN++] = { (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h }; };
  if (hdScreen == HD_MENU) {
    if (hdUrl[0] && hdToken[0])
      for (byte i = 0; i < hdPageCount; i++) add(4 + (i % 2) * 158, HD_BAR + 4 + (i / 2) * 41, 154, 37);
  } else if (hdScreen == HD_PAGE) {
    HdPage &p = hdPages[hdPage];
    for (byte i = 0; i < p.keyCount; i++) {
      if (!hdKeys[p.keyFirst + i].svc) continue;
      int x, y, w, h;
      key_rect(i, x, y, w, h);
      add(x, y, w, h);
    }
    for (byte i = 0; i < hdEntN; i++) { int x, y, w, h; tile_rect(i, x, y, w, h); add(x, y, w, h); }
    if (hd_has_next()) add(HD_W - 80, 0, 80, HD_BAR);
  } else {
    for (byte i = 0; i < hdBtnN; i++) add(hdBtn[i].x, hdBtn[i].y, hdBtn[i].w, hdBtn[i].h);
  }
}

static void hd_focus_paint(const HdRect &r, bool on) {
  if (r.y < HD_BAR) {                                          // in de titelbalk: binnen de rechthoek
    uint16_t c = on ? 0xFFE0 : C_BAR;
    tft.drawRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, c);
    tft.drawRect(r.x + 2, r.y + 2, r.w - 4, r.h - 4, c);
  } else {                                                     // eromheen, in de ruimte tussen de knoppen
    uint16_t c = on ? 0xFFE0 : C_BG;
    tft.drawRoundRect(r.x - 2, r.y - 2, r.w + 4, r.h + 4, 8, c);
    tft.drawRoundRect(r.x - 1, r.y - 1, r.w + 2, r.h + 2, 7, c);
  }
}

// scherm veranderd: plek kiezen. Terug in het menu: de pagina waar je vandaan kwam; terug op een pagina: de
// tegel van het detailscherm; anders linksboven.
static void hd_focus_sync() {
  static byte lastScreen = HD_MENU;
  hd_targets();
  uint32_t sig = hdScreen | (hdPage << 4) | (hdScroll << 12) | ((hdScreen == HD_DETAIL ? hdSel : 0) << 20) | ((uint32_t)hdTgtN << 26);
  if (sig == hdFocusSig && hdFocus >= 0 && hdFocus < hdTgtN) return;
  bool same = (sig & 0x3FFFFFF) == (hdFocusSig & 0x3FFFFFF);   // zelfde scherm, alleen een ander aantal
  hdFocusSig = sig;
  byte from = lastScreen;
  lastScreen = hdScreen;
  if (same && hdFocus >= 0) { if (hdFocus >= hdTgtN) hdFocus = hdTgtN - 1; return; }
  hdFocus = -1;
  if (!hdTgtN) return;
  if (hdScreen == HD_MENU && hdPage < hdTgtN && from != HD_MENU) hdFocus = hdPage;
  else if (hdScreen == HD_PAGE && from == HD_DETAIL) {
    int x, y, w, h;
    tile_rect(hdSel, x, y, w, h);
    for (byte i = 0; i < hdTgtN; i++) if (hdTgt[i].x == x && hdTgt[i].y == y) hdFocus = i;
  }
  if (hdFocus < 0) {                                           // linksboven, niet de titelbalk
    for (byte i = 0; i < hdTgtN; i++) {
      if (hdTgt[i].y < HD_BAR) continue;
      if (hdFocus < 0 || hdTgt[i].y < hdTgt[hdFocus].y || (hdTgt[i].y == hdTgt[hdFocus].y && hdTgt[i].x < hdTgt[hdFocus].x)) hdFocus = i;
    }
    if (hdFocus < 0) hdFocus = 0;
  }
}

// kader tekenen waar het hoort (en het oude weghalen, als het scherm niet al opnieuw getekend is)
static void hd_focus_show() {
  if (!hdFocusOn) return;
  hd_focus_sync();
  bool fresh = hdFocusGen != hdDrawGen;
  if (hdFocusDrawn && !fresh && (hdFocus < 0 || memcmp(&hdFocusR, &hdTgt[hdFocus], sizeof(HdRect)))) hd_focus_paint(hdFocusR, false);
  hdFocusDrawn = false;
  hdFocusGen = hdDrawGen;
  if (hdFocus < 0) return;
  hdFocusR = hdTgt[hdFocus];
  hd_focus_paint(hdFocusR, true);
  hdFocusDrawn = true;
}

// na hd_draw(): het scherm is helemaal opnieuw getekend
void hd_focus_redraw() {
  hdFocusDrawn = false;
  hd_focus_show();
}

static void hd_focus_hide() {
  if (!hdFocusOn) return;
  hdFocusOn = false;
  if (hdFocusDrawn && hdFocusGen == hdDrawGen) hd_focus_paint(hdFocusR, false);
  hdFocusDrawn = false;
}

// naar de dichtstbijzijnde plek in die richting (0 = op, 1 = neer, 2 = links, 3 = rechts)
static bool hd_focus_move(byte dir) {
  hd_focus_sync();
  if (hdFocus < 0) return false;
  const HdRect &c = hdTgt[hdFocus];
  int cx = c.x + c.w / 2, cy = c.y + c.h / 2, best = -1;
  long bestScore = 0;
  for (byte i = 0; i < hdTgtN; i++) {
    if (i == hdFocus) continue;
    const HdRect &t = hdTgt[i];
    int dx = t.x + t.w / 2 - cx, dy = t.y + t.h / 2 - cy;
    int along = dir == 0 ? -dy : dir == 1 ? dy : dir == 2 ? -dx : dx;
    int side = dir <= 1 ? abs(dx) : abs(dy);
    if (along < 4) continue;
    long score = along + 2L * side;
    if (best < 0 || score < bestScore) { best = i; bestScore = score; }
  }
  if (best < 0) return false;
  hdFocus = best;
  return true;
}

// knop op de knoppenpagina met dit label (zichtbaar op dit scherm), of -1. Hoofdletters en spaties tellen niet.
static int hd_key_with_label(const char *want) {
  if (hdScreen != HD_PAGE || !hdPages[hdPage].keyCount) return -1;
  HdPage &p = hdPages[hdPage];
  for (byte i = 0; i < p.keyCount; i++) {
    HdKey &k = hdKeys[p.keyFirst + i];
    if (!k.svc) continue;
    const char *a = k.label, *b = want;
    while (true) {
      while (*a == ' ') a++;
      while (*b == ' ') b++;
      if (tolower(*a) != tolower(*b)) break;
      if (!*a) {
        int x, y, w, h;
        key_rect(i, x, y, w, h);
        if (w > 0) return i;
        break;
      }
      a++; b++;
    }
  }
  return -1;
}

// een tik op de plek met het kader; false = scherm dicht
static bool hd_focus_tap(byte ev) {
  hd_focus_sync();
  if (hdFocus < 0) return true;
  const HdRect &r = hdTgt[hdFocus];
  return hd_handle_touch(ev, r.x + r.w / 2, r.y + r.h / 2);
}

// Hardwareknoppen in het Home Assistant-scherm (vanuit hd_run()). Geeft 0 (niets), 1 (knop gebruikt) of
// -1 (scherm dicht).
int hd_hw_poll() {
  if (!hwAddr) return 0;
  hw_update();
  uint8_t k, ev;
  int used = 0;
  while (hw_next(k, ev)) {
    used = 1;
    if (hwHasAct[k]) {                                         // eigen actie uit de lijst gaat voor
      int code = hw_do_act(k, ev);
      if (code && code != 200 && hdScreen == HD_PAGE) {        // fout: in de titelbalk
        tft.fillRect(30, 0, HD_W - 30 - 84, HD_BAR, C_BAR);
        hd_print(30, HD_BAR / 2 + 1, hd_error_text(code), C_BAD, C_BAR, 2, ML_DATUM, HD_W - 30 - 90);
      }
      continue;
    }
    // knoppenpagina met [op] [neer] [links] [rechts] [ok] (afstandsbediening): de pijltjes en OK drukken die
    // knoppen meteen in; vol+ en vol- de knoppen "Vol+" en "Vol-"
    static const char *const DIRECT[HW_KEYS] = { "[op]", "[neer]", "[links]", "[rechts]", "[ok]", nullptr, "Vol+", "Vol-" };
    int key = DIRECT[k] ? hd_key_with_label(DIRECT[k]) : -1;
    if (key >= 0) {
      bool hasHold = hdKeys[hdPages[hdPage].keyFirst + key].hsvc != nullptr;
      if (hasHold) {                                           // met lang indrukken: kort bij loslaten
        if (ev == HWE_UP) hd_key_press(key, false);
        else if (ev == HWE_LONG) hd_key_press(key, true);
      } else if (ev == HWE_PRESS || ev == HWE_REPEAT) hd_key_press(key, false);
      continue;
    }
    switch (k) {
      case HW_BACK:
        if (ev != HWE_PRESS) break;
        if (!hd_handle_touch(1, 10, 10)) return -1;            // linksboven "<" (in het menu: "< Klok")
        hd_focus_show();
        break;
      case HW_UP: case HW_DOWN: case HW_LEFT: case HW_RIGHT:
        if (ev != HWE_PRESS && ev != HWE_REPEAT) break;
        if (!hdFocusOn) { hdFocusOn = true; hd_focus_show(); break; }   // eerste keer: alleen het kader laten zien
        if (hd_focus_move(k - HW_UP)) hd_focus_show();
        else if (k == HW_DOWN && ev == HWE_PRESS && hd_has_next()) {   // onderaan: volgend scherm
          hd_handle_touch(1, HD_W - 10, 10);
          hd_focus_show();
        }
        break;
      case HW_OK:
        if (ev != HWE_UP && ev != HWE_LONG) break;
        if (!hdFocusOn) { hdFocusOn = true; hd_focus_show(); break; }
        if (!hd_focus_tap(ev == HWE_LONG ? 2 : 1)) return -1;
        hd_focus_show();
        break;
      case HW_VOLUP: case HW_VOLDOWN:                          // detailscherm van een mediaspeler of getal: - en +
        if ((ev == HWE_PRESS || ev == HWE_REPEAT) && hdScreen == HD_DETAIL) {
          char a = k == HW_VOLUP ? '+' : '-';
          for (byte i = 0; i < hdBtnN; i++) if (hdBtn[i].act == a) { hd_detail_action(a); break; }
          hd_focus_show();
        }
        break;
    }
  }
  return used;
}

// het Home Assistant-scherm gaat open: kader meteen als het met OK geopend is
void hd_hw_open() {
  hw_flush();
  hdFocusOn = hwOpenedHa && hwAddr;
  hwOpenedHa = false;
  hdFocus = -1; hdFocusSig = 0; hdFocusDrawn = false;
}

// aanraken: kader weg (tot het volgende pijltje)
void hd_hw_touched() { hd_focus_hide(); }

#endif
