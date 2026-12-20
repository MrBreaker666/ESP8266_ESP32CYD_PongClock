// Home Assistant-scherm (alleen CYD): lang aanraken van het scherm (TOUCH_LONG_MS) opent een
// aanraakscherm waarmee je Home Assistant bedient (lampen, schakelaars, thermostaat, gordijnen,
// scènes, alarm, media, sensoren en weer).
//
// - Instellen op de webpagina van de klok (Systeem > Home Assistant-scherm): adres van Home Assistant,
//   een token (langlevend toegangstoken) en de pagina's met entiteiten. De knop "Dashboards ophalen" laat
//   de browser je dashboards uit Home Assistant lezen en vult de pagina's zelf in.
// - De klok praat met Home Assistant via de REST API (GET /api/states/<id>, POST /api/services/...).
// - Alleen zolang het scherm open is, praat de klok met Home Assistant. Korte time-outs; lukt verbinden niet,
//   dan wacht de klok even (HD_RETRY_MS) voor een nieuwe poging. De klok zelf loopt intussen gewoon door.
// - Opslag: LittleFS (partitie "Minimal SPIFFS"): /hd_conn.txt (adres en token) en /hd_pages.txt (pagina's).

#if BOARD_CYD
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>

#define HD_PAGES_MAX  10        // pagina's (dashboards)
#define HD_ENT_MAX    24        // entiteiten per pagina
#define HD_TEXT_MAX   16000     // tekst met alle pagina's (bytes)
#define HD_KEYS_MAX   200       // knoppen op knoppenpagina's, samen
#define HD_KEY_ROWS   8         // rijen per knoppenpagina
#define HD_KEY_COLS   6         // knoppen per rij (meer: volgende rij)
#define HD_TEST_MAX   12        // test vanaf de webpagina: zoveel entiteiten controleren
#define HD_TEST_MS    8000UL    // ... maar niet langer dan dit
#define HD_TILES      8         // tegels per scherm (2 x 4)
#define HD_ROWS_MAX   160       // rijen van gemengde pagina's, samen
#define HD_MIX_ROWS   4         // rijen per scherm op een gemengde pagina
#define HD_URL_MAX    96
#define HD_TOKEN_MAX  300

static const char HD_CONN_FILE[] = "/hd_conn.txt";
static const char TC_FILE[] = "/touch_cal.txt";           // kalibratie van de touch: "x0 x1 y0 y1"
static const char HD_PAGES_FILE[] = "/hd_pages.txt";

static bool hdFs = false;                  // LittleFS gestart
static bool hdReady = false;               // setup() is klaar: lang aanraken opent nu het scherm
static char hdUrl[HD_URL_MAX];             // bijv. http://192.168.1.10:8123 (zonder / aan het eind)
static char hdToken[HD_TOKEN_MAX];
static uint16_t hdTimeout = HD_TIMEOUT_DEFAULT_S;  // zo veel seconden niets aangeraakt: terug naar de klok (0 = nooit)
static char *hdBuf = nullptr;              // pagina-tekst, in stukjes geknipt
static HdPage hdPages[HD_PAGES_MAX];
static byte hdPageCount = 0;
static const char *hdIds[HD_PAGES_MAX * HD_ENT_MAX];
static const char *hdNames[HD_PAGES_MAX * HD_ENT_MAX];   // eigen naam (na |) of nullptr
static uint16_t hdIdCount = 0;
static HdKey hdKeys[HD_KEYS_MAX];
static HdRow hdRows[HD_ROWS_MAX];
static uint8_t hdRowCount = 0;
static bool hd_mixed(const HdPage &p) { return p.count && p.keyCount; }   // tegels en knoppen op één pagina
static bool hd_keys_only(const HdPage &p) { return p.keyCount && !p.count; }
static byte hdKeyCount = 0;

// ---------------------------------------------------------------- opslag

static String hd_read_file(const char *path) {
  String s;
  if (!hdFs) return s;
  File f = LittleFS.open(path, "r");
  if (!f) return s;
  s = f.readString();
  f.close();
  return s;
}

static bool hd_write_file(const char *path, const String &s) {
  if (!hdFs) return false;
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  size_t n = f.print(s);
  f.close();
  return n == s.length();
}

// knop-regel in stukken: "veld | veld | veld"; lege velden worden nullptr
static char *hd_trim(char *s) {
  while (*s == ' ' || *s == '\t') s++;
  char *e = s + strlen(s);
  while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
  return s;
}
static byte hd_split(char *s, char **f, byte max) {
  byte n = 0;
  while (s && n < max) {
    char *bar = strchr(s, '|');
    if (bar) *bar = 0;
    char *t = hd_trim(s);
    f[n++] = *t ? t : nullptr;
    s = bar ? bar + 1 : nullptr;
  }
  return n;
}

// "> Label | domein.dienst | entiteit | {data} || domein.dienst | entiteit | {data}" (na || = lang indrukken).
// Korte vorm "> Label | {data} || {data}": dienst, entiteit en data uit de standaard-regel van de pagina (d[]).
static void hd_parse_key(char *line, byte row, char **d) {
  if (hdKeyCount >= HD_KEYS_MAX) return;
  char *hold = strstr(line, "||");
  if (hold) { *hold = 0; hold += 2; }
  char *f[4] = { nullptr, nullptr, nullptr, nullptr }, *h[3] = { nullptr, nullptr, nullptr };
  hd_split(line, f, 4);
  if (hold) hd_split(hold, h, 3);
  if (f[0] && !strcmp(f[0], ".") && !f[1]) {                  // "> ." = lege plek (ruimte tussen knoppen)
    hdKeys[hdKeyCount++] = { "", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, row };
    return;
  }
  HdKey k = { f[0] ? f[0] : "?", f[1], f[2], f[3], h[0], h[1], h[2], nullptr, nullptr, row };
  if (f[1] && f[1][0] == '{') {                                // korte vorm
    if (!d[0]) return;                                         // geen standaard-regel: de knop weet geen dienst
    k.svc = d[0]; k.ent = d[1]; k.pdata = d[2]; k.data = f[1];
  }
  if (h[0] && h[0][0] == '{') {
    if (d[0]) { k.hsvc = d[0]; k.hent = d[1]; k.hpdata = d[2]; k.hdata = h[0]; }
    else k.hsvc = nullptr;
  }
  if (!k.svc || !strchr(k.svc, '.')) return;                   // zonder dienst doet de knop niets
  if (k.hsvc && !strchr(k.hsvc, '.')) k.hsvc = nullptr;
  hdKeys[hdKeyCount++] = k;
}

// "# Titel" begint een pagina, elke andere regel is een entiteit (bijv. light.woonkamer).
// Een regel die met > begint is een knop (knoppenpagina), een regel met alleen - begint een nieuwe rij knoppen.
// Staan er tegels en knoppen op één pagina, dan is het een gemengde pagina: rijen (hdRows) in de volgorde van de
// lijst, tegels twee naast elkaar, knoppen op eigen rijen, HD_MIX_ROWS rijen per scherm.
static void hd_parse_pages(const String &text) {
  free(hdBuf);
  hdBuf = (char *)malloc(text.length() + 1);
  hdPageCount = 0; hdIdCount = 0; hdKeyCount = 0; hdRowCount = 0;
  if (!hdBuf) return;
  int row = 0, rowN = 0;                                       // huidige rij knoppen en hoeveel erin
  char *def[3] = { nullptr, nullptr, nullptr };                // standaard-regel van de pagina
  memcpy(hdBuf, text.c_str(), text.length() + 1);
  char *save = nullptr;
  for (char *line = strtok_r(hdBuf, "\r\n", &save); line; line = strtok_r(nullptr, "\r\n", &save)) {
    while (*line == ' ' || *line == '\t') line++;
    char *end = line + strlen(line);
    while (end > line && (end[-1] == ' ' || end[-1] == '\t')) *--end = 0;
    if (!*line) continue;
    if (*line == '#') {
      if (hdPageCount >= HD_PAGES_MAX) break;
      line++;
      while (*line == ' ') line++;
      hdPages[hdPageCount++] = { *line ? line : "Pagina", hdIdCount, 0, hdKeyCount, 0, hdRowCount, 0 };
      row = 0; rowN = 0;
      def[0] = def[1] = def[2] = nullptr;
      continue;
    }
    if (*line == '=') {                                        // "= dienst | entiteit | {data}": standaard voor korte knoppen
      def[0] = def[1] = def[2] = nullptr;
      hd_split(line + 1, def, 3);
      if (def[0] && !strchr(def[0], '.')) def[0] = nullptr;
      continue;
    }
    if (*line == '-' && !line[1]) { if (rowN) { row++; rowN = 0; } continue; }
    if (*line == '>') {
      if (!hdPageCount) hdPages[hdPageCount++] = { "Knoppen", hdIdCount, 0, hdKeyCount, 0, hdRowCount, 0 };
      if (rowN >= HD_KEY_COLS) { row++; rowN = 0; }
      if (row >= 60) continue;                                 // knoppenpagina: alleen de eerste HD_KEY_ROWS rijen
      byte before = hdKeyCount;
      hd_parse_key(line + 1, row, def);
      if (hdKeyCount > before) {
        HdPage &kp = hdPages[hdPageCount - 1];
        if (!rowN && hdRowCount < HD_ROWS_MAX) { hdRows[hdRowCount++] = { 1, (uint8_t)row, 0 }; kp.rowCount++; }   // nieuwe knoppenrij
        rowN++; kp.keyCount++;
      }
      continue;
    }
    // "light.keuken | Keuken": na | staat een eigen naam voor de tegel; anders de naam uit Home Assistant
    const char *own = nullptr;
    char *bar = strchr(line, '|');
    if (bar) {
      *bar = 0;
      char *n = bar + 1;
      while (*n == ' ' || *n == '\t') n++;
      if (*n) own = n;
    }
    char *sp = strpbrk(line, " \t");             // van de rest alleen het eerste woord: de entiteit
    if (sp) *sp = 0;
    if (!strchr(line, '.') || strlen(line) > 63) continue;
    if (!hdPageCount) hdPages[hdPageCount++] = { "Home Assistant", hdIdCount, 0, hdKeyCount, 0, hdRowCount, 0 };
    HdPage &p = hdPages[hdPageCount - 1];
    if (p.count >= HD_ENT_MAX || hdIdCount >= HD_PAGES_MAX * HD_ENT_MAX) continue;
    hdNames[hdIdCount] = own;
    hdIds[hdIdCount++] = line;
    p.count++;
    if (rowN) { row++; rowN = 0; }                             // knoppen hierna: op een nieuwe rij
    // rijen voor een gemengde pagina: twee tegels naast elkaar, tot er knoppen tussen komen
    if (p.rowCount && hdRows[hdRowCount - 1].kind == 0 && hdRows[hdRowCount - 1].n < 2) hdRows[hdRowCount - 1].n++;
    else if (hdRowCount < HD_ROWS_MAX) { hdRows[hdRowCount++] = { 0, (uint8_t)(p.count - 1), 1 }; p.rowCount++; }
  }
  // lege pagina's weglaten
  byte k = 0;
  for (byte i = 0; i < hdPageCount; i++) if (hdPages[i].count || hdPages[i].keyCount) hdPages[k++] = hdPages[i];
  hdPageCount = k;
}

static void hd_load() {
  String c = hd_read_file(HD_CONN_FILE);
  int nl = c.indexOf('\n');
  String u = nl < 0 ? c : c.substring(0, nl), t = nl < 0 ? String() : c.substring(nl + 1);
  int nl2 = t.indexOf('\n');                    // derde regel: time-out in seconden (ontbreekt: standaard)
  String to = nl2 < 0 ? String() : t.substring(nl2 + 1);
  if (nl2 >= 0) t.remove(nl2);
  u.trim(); t.trim(); to.trim();
  hdTimeout = to.length() ? constrain(to.toInt(), 0, HD_TIMEOUT_MAX_S) : HD_TIMEOUT_DEFAULT_S;
  strlcpy(hdUrl, u.c_str(), sizeof(hdUrl));
  strlcpy(hdToken, t.c_str(), sizeof(hdToken));
  hd_parse_pages(hd_read_file(HD_PAGES_FILE));
  Serial.printf("hd: %s, %d pagina's, %d entiteiten\n", hdUrl[0] ? hdUrl : "(geen adres)", hdPageCount, hdIdCount);
}

// kalibratie van de touch laden (bij het opstarten)
static void tc_load() {
  int a, b, c, d;
  String s = hd_read_file(TC_FILE);
  if (sscanf(s.c_str(), "%d %d %d %d", &a, &b, &c, &d) == 4 && abs(b - a) >= 1000 && abs(d - c) >= 1000) {
    tcX0 = a; tcX1 = b; tcY0 = c; tcY1 = d; tcCal = true;
    Serial.printf("touch: kalibratie x %d..%d, y %d..%d\n", a, b, c, d);
  }
}

void hd_setup() {
  hdFs = LittleFS.begin(true);               // de eerste keer wordt de partitie geformatteerd
  if (!hdFs) Serial.println(F("hd: LittleFS start niet (partitie Minimal SPIFFS gekozen?)"));
  hd_load();
  tc_load();
}

// webpagina en Home Assistant: kalibratiescherm openen (in de hoofdlus) of terug naar de standaardwaarden
void touch_cal_request() { touchCalReq = true; }
bool touch_calibrated() { return tcCal; }
void touch_cal_reset() {
  if (hdFs) LittleFS.remove(TC_FILE);
  tcX0 = TOUCH_SWAP_LR ? HD_TOUCH_X_MAX : HD_TOUCH_X_MIN; tcX1 = TOUCH_SWAP_LR ? HD_TOUCH_X_MIN : HD_TOUCH_X_MAX;
  tcY0 = HD_TOUCH_FLIP_Y ? HD_TOUCH_Y_MAX : HD_TOUCH_Y_MIN; tcY1 = HD_TOUCH_FLIP_Y ? HD_TOUCH_Y_MIN : HD_TOUCH_Y_MAX;
  tcCal = false;
  Serial.println(F("touch: kalibratie terug naar standaard"));
}

static TaskHandle_t hdLoopTask = nullptr;  // de taak van setup()/loop(): alleen daar mag het scherm open

void hd_ready() { hdReady = true; touchLongOk = true; hdLoopTask = xTaskGetCurrentTaskHandle(); }

// fabrieksreset: alles van het Home Assistant-scherm wissen
void hd_erase() {
  if (!hdFs) hdFs = LittleFS.begin(true);
  if (!hdFs) return;
  LittleFS.remove(HD_CONN_FILE);
  LittleFS.remove(HD_PAGES_FILE);
}

// voor de webpagina
const char *hd_url() { return hdUrl; }
const char *hd_token() { return hdToken; }
bool hd_has_token() { return hdToken[0] != 0; }
String hd_pages_text() { return hd_read_file(HD_PAGES_FILE); }
int hd_page_count() { return hdPageCount; }
int hd_key_count() { return hdKeyCount; }
int hd_timeout() { return hdTimeout; }
int hd_entity_count() { return hdIdCount; }
bool hd_fs_ok() { return hdFs; }

// pagina's opslaan (de webpagina stuurt ze los, als platte tekst: zie handle_hapages() in web.ino)
bool hd_save_pages(String &p) {                                // past p aan (geen kopie: scheelt geheugen)
  p.replace("\r", "");
  if (p.length() > HD_TEXT_MAX) p.remove(HD_TEXT_MAX);
  bool ok = hd_write_file(HD_PAGES_FILE, p);
  hd_parse_pages(p);
  Serial.printf("hd: pagina's opgeslagen (%u tekens, %s), %d pagina's, heap %u\n", p.length(), ok ? "ok" : "MISLUKT",
                hdPageCount, ESP.getFreeHeap());
  return ok;
}

// opslaan vanaf de webpagina; token leeg = oude houden; pages nullptr = pagina's niet veranderen
bool hd_save(const char *url, const char *token, bool clearToken, String *pages, int timeoutS) {
  hdTimeout = constrain(timeoutS, 0, HD_TIMEOUT_MAX_S);
  String u = url;
  u.trim();
  while (u.endsWith("/")) u.remove(u.length() - 1);
  if (u.length() && !u.startsWith("http://") && !u.startsWith("https://")) u = "http://" + u;
  strlcpy(hdUrl, u.c_str(), sizeof(hdUrl));
  if (clearToken) hdToken[0] = 0;
  else if (token && token[0]) strlcpy(hdToken, token, sizeof(hdToken));
  bool ok = hd_write_file(HD_CONN_FILE, String(hdUrl) + "\n" + hdToken + "\n" + hdTimeout + "\n");
  if (pages) ok = hd_save_pages(*pages) && ok;
  return ok;
}

// ---------------------------------------------------------------- Home Assistant (REST)

static WiFiClient hdPlain;
static WiFiClientSecure *hdTls = nullptr;
static HTTPClient hdHttp;                  // blijft bestaan: dan kan de verbinding open blijven (keep-alive)
static int hdLast = 0;                     // laatste resultaat: HTTP-code, of < 0 bij een fout
static unsigned long hdFailAt = 0;         // tijdstip van de laatste mislukte verbinding (0 = geen)

#define HD_ERR_WIFI   -100
#define HD_ERR_CONFIG -101

static int hd_request(const char *path, const char *body, String *resp, bool force = false) {
  if (WiFi.status() != WL_CONNECTED) return hdLast = HD_ERR_WIFI;
  if (!hdUrl[0] || !hdToken[0]) return hdLast = HD_ERR_CONFIG;
  if (!force && hdFailAt && millis() - hdFailAt < HD_RETRY_MS) return hdLast;
  hdHttp.setConnectTimeout(HD_CONNECT_MS);
  hdHttp.setTimeout(HD_TIMEOUT_MS);
  hdHttp.setReuse(true);
  String url = String(hdUrl) + path;
  bool ok;
  if (!strncmp(hdUrl, "https:", 6)) {
    if (!hdTls) { hdTls = new WiFiClientSecure; hdTls->setInsecure(); }   // geen certificaatcontrole (eigen netwerk)
    ok = hdHttp.begin(*hdTls, url);
  } else {
    ok = hdHttp.begin(hdPlain, url);
  }
  if (!ok) { hdFailAt = millis() | 1; return hdLast = HTTPC_ERROR_CONNECTION_REFUSED; }
  hdHttp.addHeader(F("Authorization"), String(F("Bearer ")) + hdToken);
  unsigned long t0 = millis();
  int code;
  if (body) {
    hdHttp.addHeader(F("Content-Type"), F("application/json"));
    code = hdHttp.POST((uint8_t *)body, strlen(body));
  } else {
    code = hdHttp.GET();
  }
  if (code > 0) {
    int size = hdHttp.getSize();
    if (resp && code == 200 && size < 12000) *resp = hdHttp.getString();   // size -1 = onbekend (chunked)
    else if (size != 0) {                                                    // antwoord leeglezen, voor keep-alive
      String r = hdHttp.getString();
      if (code == 400) Serial.printf("hd: Home Assistant zegt: %.200s\n", r.c_str());   // waarom ongeldig
    }
    hdFailAt = 0;
  } else {
    hdFailAt = millis() | 1;
  }
  hdHttp.end();
  unsigned long dt = millis() - t0;
  if (code != 200 || dt > 800) Serial.printf("hd: %s %s -> %d (%lu ms)\n", body ? "POST" : "GET", path, code, dt);
  return hdLast = code;
}

// test vanaf de webpagina: GET /api/ (geeft {"message":"API running."})
// verbinding en token testen: /api/config (en anders /api/) moet 200 geven; 401 = token fout
static int hdTestCodes[2];                 // antwoord op /api/config en /api/ (voor de melding)
int hd_test() {
  int code = hd_request("/api/config", nullptr, nullptr, true);
  hdTestCodes[0] = code; hdTestCodes[1] = 0;
  if (code != 200 && code > 0 && code != 401) {
    int c2 = hd_request("/api/", nullptr, nullptr, true);
    hdTestCodes[1] = c2;
    if (c2 == 200) code = 200;
  }
  Serial.printf("hd: test %s -> /api/config %d, /api/ %d\n", hdUrl, hdTestCodes[0], hdTestCodes[1]);
  return hdLast = code;
}

// test vanaf de webpagina: eerst verbinding en token, daarna of (een deel van) de entiteiten uit de lijst
// bestaan. De uitleg staat daarna in hd_test_info() (voor de melding op de webpagina).
static String hdTestInfo;
const String &hd_test_info() { return hdTestInfo; }

static const char *hd_test_error(int code) {
  switch (code) {
    case 401: return "het token klopt niet (401). Maak in Home Assistant een nieuw langlevend toegangstoken.";
    case 403: return "geen toegang (403).";
    case 404: return "op dit adres antwoordt geen Home Assistant (404). Controleer adres en poort; bij een reverse proxy zonder extra pad.";
    case HD_ERR_WIFI: return "de klok heeft geen WiFi.";
    case HD_ERR_CONFIG: return "adres of token ontbreekt.";
    default: break;
  }
  static char b[64];
  if (code < 0) snprintf(b, sizeof(b), "niet bereikbaar (fout %d). Klopt het adres (http/https, poort)?", code);
  else snprintf(b, sizeof(b), "onverwacht antwoord (%d).", code);
  return b;
}

int hd_test_full() {
  hdTestInfo = "";
  int code = hd_test();
  if (code != 200 && code != 401 && code != HD_ERR_WIFI && code != HD_ERR_CONFIG) {
    // kan een tijdelijke hapering zijn (Home Assistant herstart, proxy, WiFi): na even wachten nog een keer
    (delay)(1500);
    code = hd_test();
  }
  if (code != 200) {
    hdTestInfo = String("Home Assistant: ") + hd_test_error(code);
    if (code != 401 && code != HD_ERR_WIFI && code != HD_ERR_CONFIG)
      hdTestInfo += " Dit kan ook tijdelijk zijn (bijv. Home Assistant start net op): probeer het zo nog eens.";
    hdTestInfo += String(" (") + hdUrl + "/api/config: " + hdTestCodes[0];
    if (hdTestCodes[1]) hdTestInfo += String(", /api/: ") + hdTestCodes[1];
    hdTestInfo += ")";
    return code;
  }
  hdTestInfo = "Verbinding en token in orde.";
  // entiteiten uit de lijst controleren (tegels en knoppen), hooguit HD_TEST_MAX stuks en HD_TEST_MS lang
  const char *seen[HD_TEST_MAX];
  byte n = 0, missing = 0, failed = 0;
  String miss;
  unsigned long t0 = millis();
  uint16_t total = hdIdCount + hdKeyCount * 2;
  for (uint16_t i = 0; i < total && n < HD_TEST_MAX && millis() - t0 < HD_TEST_MS; i++) {
    const char *id = i < hdIdCount ? hdIds[i] : ((i - hdIdCount) % 2 ? hdKeys[(i - hdIdCount) / 2].hent : hdKeys[(i - hdIdCount) / 2].ent);
    if (!id || !*id || !strchr(id, '.')) continue;
    bool dup = false;
    for (byte k = 0; k < n; k++) if (!strcmp(seen[k], id)) { dup = true; break; }
    if (dup) continue;
    seen[n++] = id;
    char path[96];
    snprintf(path, sizeof(path), "/api/states/%s", id);
    int c = hd_request(path, nullptr, nullptr, true);
    if (c == 404) c = hd_request(path, nullptr, nullptr, true);   // 404 nog een keer bevestigen
    if (c != 200 && c != 404) failed++;
    if (c == 404) {
      if (missing < 4) { if (missing) miss += ", "; miss += id; }
      missing++;
    }
  }
  char m[64];
  snprintf(m, sizeof(m), " %d entiteit%s gecontroleerd", n, n == 1 ? "" : "en");
  hdTestInfo += m;
  if (missing) {
    hdTestInfo += "; niet gevonden in Home Assistant: " + miss;
    if (missing > 4) hdTestInfo += String(" (en ") + (missing - 4) + " meer)";
    hdTestInfo += ".";
  } else if (!failed) hdTestInfo += ", alle gevonden.";
  else hdTestInfo += ", geen ontbrekende gevonden.";
  if (failed) hdTestInfo += String(" ") + failed + " gaf" + (failed == 1 ? "" : "en") + " nu geen antwoord (tijdelijk?), probeer het zo nog eens.";
  hdLast = 200;
  return 200;
}

static const char *hd_error_text(int code) {
  switch (code) {
    case 200: case 201: return "verbonden";
    case HD_ERR_WIFI: return "geen WiFi";
    case HD_ERR_CONFIG: return "adres of token ontbreekt";
    case 401: return "token ongeldig (401)";
    case 403: return "geen toegang (403)";
    case 404: return "entiteit niet gevonden (404)";
    case 400: return "ongeldige opdracht (400)";
    default: return code < 0 ? "Home Assistant niet bereikbaar" : "fout van Home Assistant";
  }
}

// ---- kleine JSON-hulp: HA stuurt {"entity_id":..,"state":..,"attributes":{..},..}

static const char *js_find(const char *s, const char *key) {
  char pat[40];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  const char *p = strstr(s, pat);
  if (!p) return nullptr;
  p += strlen(pat);
  while (*p == ' ') p++;
  return p;
}

static void utf8_put(char *out, size_t n, size_t &k, unsigned cp) {
  if (cp < 0x80) { if (k + 1 < n) out[k++] = cp; }
  else if (cp < 0x800) { if (k + 2 < n) { out[k++] = 0xC0 | (cp >> 6); out[k++] = 0x80 | (cp & 0x3F); } }
  else if (k + 3 < n) { out[k++] = 0xE0 | (cp >> 12); out[k++] = 0x80 | ((cp >> 6) & 0x3F); out[k++] = 0x80 | (cp & 0x3F); }
}

static bool js_str(const char *s, const char *key, char *out, size_t n) {
  out[0] = 0;
  const char *p = js_find(s, key);
  if (!p || *p != '"') return false;
  p++;
  size_t k = 0;
  while (*p && *p != '"') {
    char c = *p++;
    if (c == '\\' && *p) {
      c = *p++;
      if (c == 'u') {
        char h[5] = { 0 };
        for (int i = 0; i < 4 && *p; i++) h[i] = *p++;
        utf8_put(out, n, k, strtoul(h, nullptr, 16));
        continue;
      }
      if (c == 'n' || c == 't' || c == 'r') c = ' ';
    }
    if (k + 1 < n) out[k++] = c;
  }
  out[k] = 0;
  return true;
}

static float js_num(const char *s, const char *key) {
  const char *p = js_find(s, key);
  if (!p || !(*p == '-' || (*p >= '0' && *p <= '9'))) return NAN;
  return atof(p);
}

// ---------------------------------------------------------------- entiteiten op het scherm

static HdEnt hdEnt[HD_TILES];
static byte hdEntN = 0;

static void hd_ent_set(byte i, const char *id, const char *own) {
  HdEnt &e = hdEnt[i];
  memset(&e, 0, sizeof(e));
  strlcpy(e.id, id, sizeof(e.id));
  if (own) { strlcpy(e.name, own, sizeof(e.name)); e.ownName = true; }
  e.bri = e.pos = e.temp = e.ctemp = e.vol = e.nmin = e.nmax = e.nstep = e.feat = NAN;
}

static time_t hd_iso_time(const char *s);

static void hd_fetch(byte i) {
  HdEnt &e = hdEnt[i];
  char path[96];
  snprintf(path, sizeof(path), "/api/states/%s", e.id);
  String r;
  int code = hd_request(path, nullptr, &r);
  e.at = millis() | 1;
  if (code != 200) {
    e.ok = false;
    if (code == 404) strlcpy(e.state, "bestaat niet", sizeof(e.state));
    return;
  }
  const char *s = r.c_str();
  e.ok = true;
  js_str(s, "state", e.state, sizeof(e.state));
  if (!e.ownName && !js_str(s, "friendly_name", e.name, sizeof(e.name))) strlcpy(e.name, strchr(e.id, '.') + 1, sizeof(e.name));
  js_str(s, "unit_of_measurement", e.unit, sizeof(e.unit));
  js_str(s, "device_class", e.devclass, sizeof(e.devclass));
  if (!js_str(s, "media_title", e.extra, sizeof(e.extra))) js_str(s, "hvac_action", e.extra, sizeof(e.extra));
  e.bri = js_num(s, "brightness");
  e.pos = js_num(s, "current_position");
  e.temp = js_num(s, "temperature");
  e.ctemp = js_num(s, "current_temperature");
  e.vol = js_num(s, "volume_level");
  e.nmin = js_num(s, "min");
  e.nmax = js_num(s, "max");
  e.nstep = js_num(s, "step");
  e.feat = js_num(s, "supported_features");
  char t[40];
  e.changed = js_str(s, "last_changed", t, sizeof(t)) ? hd_iso_time(t) : 0;
}

// domein van een entiteit, bijv. "light"
static bool hd_dom(const HdEnt &e, const char *d) {
  size_t n = strlen(d);
  return !strncmp(e.id, d, n) && e.id[n] == '.';
}

static bool hd_is_on(const HdEnt &e) {
  const char *s = e.state;
  return !strcmp(s, "on") || !strcmp(s, "open") || !strcmp(s, "opening") || !strcmp(s, "playing") ||
         !strcmp(s, "heat") || !strcmp(s, "cool") || !strcmp(s, "heat_cool") || !strcmp(s, "auto") ||
         !strcmp(s, "unlocked") || !strcmp(s, "home") || !strncmp(s, "armed", 5) || !strcmp(s, "triggered") ||
         !strcmp(s, "cleaning") || !strcmp(s, "mowing") || !strcmp(s, "active");
}

// soorten met een eigen detailscherm (driehoekje rechtsonder op de tegel)
static bool hd_climate(const HdEnt &e) { return hd_dom(e, "climate") || hd_dom(e, "water_heater"); }
static bool hd_cover(const HdEnt &e) { return hd_dom(e, "cover") || hd_dom(e, "valve"); }
static bool hd_number(const HdEnt &e) { return hd_dom(e, "number") || hd_dom(e, "input_number"); }
static bool hd_has_detail(const HdEnt &e) {
  return hd_cover(e) || hd_climate(e) || hd_number(e) || hd_dom(e, "media_player") || hd_dom(e, "alarm_control_panel") ||
         hd_dom(e, "lock") || hd_dom(e, "light") || hd_dom(e, "counter");
}

// wat een tik op de tegel doet; svc = nullptr: niets te bedienen (dan opent een tik het infoscherm)
static HdTap hd_tap(const HdEnt &e) {
  static const char *const TOGGLE[] = { "light", "switch", "input_boolean", "fan", "humidifier", "siren", "automation", "remote" };
  for (const char *d : TOGGLE) if (hd_dom(e, d)) return { nullptr, "toggle", "Aan/uit" };
  const char *s = e.state;
  if (hd_dom(e, "scene") || hd_dom(e, "script")) return { nullptr, "turn_on", "Start" };
  if (hd_dom(e, "button") || hd_dom(e, "input_button")) return { nullptr, "press", "Indrukken" };
  if (hd_dom(e, "vacuum")) return !strcmp(s, "cleaning") ? HdTap{ nullptr, "return_to_base", "Terug" } : HdTap{ nullptr, "start", "Start" };
  if (hd_dom(e, "lawn_mower")) return !strcmp(s, "mowing") ? HdTap{ nullptr, "dock", "Terug" } : HdTap{ nullptr, "start_mowing", "Maaien" };
  if (hd_dom(e, "select") || hd_dom(e, "input_select")) return { nullptr, "select_next", "Volgende" };
  if (hd_dom(e, "timer")) return !strcmp(s, "active") ? HdTap{ nullptr, "pause", "Pauze" } : HdTap{ nullptr, "start", "Start" };
  if (hd_dom(e, "group") && (!strcmp(s, "on") || !strcmp(s, "off"))) return { "homeassistant", "toggle", "Aan/uit" };
  return { nullptr, nullptr, nullptr };
}

// ---------------------------------------------------------------- tekst

// UTF-8 -> ASCII (het lettertype van het scherm kent geen accenten): é -> e, ë -> e, ß -> ss, ...
static void hd_ascii(const char *in, char *out, size_t n) {
  static const char MAP[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";   // U+00C0..U+00FF
  size_t k = 0;
  const uint8_t *p = (const uint8_t *)in;
  while (*p && k + 1 < n) {
    uint8_t c = *p;
    if (c < 0x80) { out[k++] = c; p++; continue; }
    unsigned cp = 0; int len = 0;
    if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; len = 1; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; len = 2; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; len = 3; }
    p++;
    for (int i = 0; i < len && (*p & 0xC0) == 0x80; i++) cp = (cp << 6) | (*p++ & 0x3F);
    char r = '?';
    if (cp == 0xB0) r = '\xF8';                  // graden-teken in het GLCD-lettertype
    else if (cp == 0xDF) { if (k + 2 < n) { out[k++] = 's'; r = 's'; } }
    else if (cp >= 0xC0 && cp <= 0xFF) r = MAP[cp - 0xC0];
    else if (cp == 0x2013 || cp == 0x2014) r = '-';
    else if (cp == 0x2019 || cp == 0x2018) r = '\'';
    else if (cp == 0x20AC) r = 'E';
    else if (cp >= 0x1F000) continue;             // emoji: weglaten
    out[k++] = r;
  }
  out[k] = 0;
}

static const char *hd_tr(const char *s) {
  static const char *const T[][2] = {
    {"on", "Aan"}, {"off", "Uit"}, {"open", "Open"}, {"closed", "Dicht"}, {"opening", "Gaat open"},
    {"closing", "Gaat dicht"}, {"unavailable", "Niet bereikbaar"}, {"unknown", "Onbekend"},
    {"playing", "Speelt"}, {"paused", "Pauze"}, {"idle", "Rust"}, {"standby", "Stand-by"}, {"buffering", "Laden"},
    {"heat", "Verwarmen"}, {"cool", "Koelen"}, {"auto", "Auto"}, {"heat_cool", "Auto"}, {"dry", "Drogen"},
    {"fan_only", "Ventileren"}, {"heating", "Verwarmt"}, {"cooling", "Koelt"},
    {"disarmed", "Uitgeschakeld"}, {"armed_home", "Thuis"}, {"armed_away", "Afwezig"}, {"armed_night", "Nacht"},
    {"armed_vacation", "Vakantie"}, {"armed_custom_bypass", "Aangepast"}, {"arming", "Wordt ingeschakeld"},
    {"disarming", "Wordt uitgeschakeld"}, {"pending", "Wacht"}, {"triggered", "ALARM!"},
    {"locked", "Op slot"}, {"unlocked", "Open"}, {"locking", "Gaat op slot"}, {"unlocking", "Gaat open"},
    {"jammed", "Klemt"}, {"home", "Thuis"}, {"not_home", "Weg"}, {"recording", "Neemt op"}, {"streaming", "Live"},
    {"sunny", "Zonnig"}, {"clear-night", "Helder"}, {"cloudy", "Bewolkt"}, {"partlycloudy", "Half bewolkt"},
    {"rainy", "Regen"}, {"pouring", "Hoosbui"}, {"snowy", "Sneeuw"}, {"snowy-rainy", "Natte sneeuw"},
    {"fog", "Mist"}, {"windy", "Wind"}, {"windy-variant", "Wind"}, {"lightning", "Onweer"},
    {"lightning-rainy", "Onweer"}, {"hail", "Hagel"}, {"exceptional", "Bijzonder"},
    {"cleaning", "Zuigt"}, {"docked", "In station"}, {"returning", "Gaat terug"}, {"mowing", "Maait"},
    {"error", "Fout"}, {"active", "Loopt"}, {"above_horizon", "Zon op"}, {"below_horizon", "Zon onder"},
  };
  for (auto &t : T) if (!strcmp(s, t[0])) return t[1];
  return s;
}

// ISO-tijd uit Home Assistant (bijv. 2026-12-09T18:00:00.123+00:00) -> Unix-tijd; 0 = onleesbaar
static time_t hd_iso_time(const char *s) {
  int Y, M, D, h, m, sec = 0;
  if (sscanf(s, "%4d-%2d-%2dT%2d:%2d:%2d", &Y, &M, &D, &h, &m, &sec) < 5 || M < 1 || M > 12) return 0;
  // dagen sinds 1970-01-01 (algoritme van Howard Hinnant)
  int y = Y - (M <= 2);
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153 * (M + (M > 2 ? -3 : 9)) + 2) / 5 + D - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  long days = (long)era * 146097 + (long)doe - 719468;
  time_t t = (time_t)days * 86400 + h * 3600 + m * 60 + sec;
  const char *z = s + 16;
  if (*z == ':') { z += 3; if (*z == '.') { z++; while (*z >= '0' && *z <= '9') z++; } }
  if ((*z == '+' || *z == '-') && strlen(z) >= 6) {
    int oh = atoi(z + 1), om = atoi(z + 4);
    long off = (oh * 60L + om) * 60L;
    t -= *z == '+' ? off : -off;
  }
  return t;
}

// toestand zoals hij op de tegel komt
static void hd_state_text(const HdEnt &e, char *b, size_t n) {
  if (!e.at) { strlcpy(b, "...", n); return; }
  if (!e.ok && !e.state[0]) { strlcpy(b, "geen verbinding", n); return; }
  const char *s = e.state;
  if (hd_dom(e, "binary_sensor") && (!strcmp(s, "on") || !strcmp(s, "off"))) {
    bool on = s[1] == 'n';
    const char *d = e.devclass;
    if (!strcmp(d, "door") || !strcmp(d, "window") || !strcmp(d, "opening") || !strcmp(d, "garage_door"))
      strlcpy(b, on ? "Open" : "Dicht", n);
    else if (!strcmp(d, "motion") || !strcmp(d, "occupancy") || !strcmp(d, "presence") || !strcmp(d, "moving"))
      strlcpy(b, on ? "Beweging" : "Rustig", n);
    else if (!strcmp(d, "connectivity")) strlcpy(b, on ? "Verbonden" : "Los", n);
    else if (!strcmp(d, "battery")) strlcpy(b, on ? "Batterij laag" : "Batterij goed", n);
    else strlcpy(b, on ? "Aan" : "Uit", n);
    return;
  }
  if (hd_dom(e, "scene") || hd_dom(e, "script") || hd_dom(e, "button") || hd_dom(e, "input_button")) {
    strlcpy(b, !strcmp(s, "on") ? "Loopt" : "Tik = start", n);
    return;
  }
  if (hd_dom(e, "update") && (!strcmp(s, "on") || !strcmp(s, "off"))) {
    strlcpy(b, s[1] == 'n' ? "Update!" : "Actueel", n);
    return;
  }
  if (hd_climate(e)) {
    char cur[12] = "", set[12] = "";
    if (!isnan(e.ctemp)) snprintf(cur, sizeof(cur), "%.1f", e.ctemp);
    if (!isnan(e.temp)) snprintf(set, sizeof(set), " > %.1f", e.temp);
    if (cur[0] || set[0]) snprintf(b, n, "%s%s", cur, set);
    else strlcpy(b, hd_tr(s), n);
    return;
  }
  if (hd_dom(e, "weather")) {
    if (!isnan(e.temp)) snprintf(b, n, "%s %.0f\xC2\xB0", hd_tr(s), e.temp);
    else strlcpy(b, hd_tr(s), n);
    return;
  }
  if (hd_dom(e, "light") && !strcmp(s, "on") && !isnan(e.bri)) {
    snprintf(b, n, "Aan %d%%", (int)(e.bri * 100 / 255 + 0.5f));
    return;
  }
  if (hd_cover(e) && !isnan(e.pos) && strcmp(s, "unavailable")) {
    snprintf(b, n, "%s %d%%", hd_tr(s), (int)e.pos);
    return;
  }
  if (hd_dom(e, "media_player") && e.extra[0] && !strcmp(s, "playing")) { strlcpy(b, e.extra, n); return; }
  // getal: hooguit 2 decimalen, met eenheid
  char *end;
  double v = strtod(s, &end);
  if (end != s && *end == 0) {
    char num[20];
    if (fabs(v) >= 100 || v == (long)v) snprintf(num, sizeof(num), "%.0f", v);
    else if (fabs(v) >= 10) snprintf(num, sizeof(num), "%.1f", v);
    else snprintf(num, sizeof(num), "%.2f", v);
    snprintf(b, n, "%s %s", num, e.unit);
    return;
  }
  if (!strcmp(e.devclass, "timestamp") || (strlen(s) >= 16 && s[4] == '-' && s[10] == 'T')) {   // ook event.*                      // 2026-12-09T18:00:00+00:00 -> 09-12 19:00 (eigen tijd)
    time_t t = hd_iso_time(s);
    if (t) {
      struct tm lt;
      localtime_r(&t, &lt);
      snprintf(b, n, "%02d-%02d %02d:%02d", lt.tm_mday, lt.tm_mon + 1, lt.tm_hour, lt.tm_min);
      return;
    }
  }
  snprintf(b, n, "%s%s%s", hd_tr(s), e.unit[0] ? " " : "", e.unit);
}

// ---------------------------------------------------------------- tekenen

#define HD_W 320
#define HD_H 240
#define HD_BAR 30
#define C_BG     0x0000
#define C_BAR    0x18E3
#define C_TILE   0x2124
#define C_ON     0xFCE5      // amber, zoals de webpagina
#define C_TEXT   0xFFFF
#define C_DIM    0x9CD3
#define C_BAD    0xF9A6
#define C_OK     0x3666
#define C_BTN    0x3186

static void hd_print(int x, int y, const char *s, uint16_t fg, uint16_t bg, byte size, byte datum, int maxw) {
  char a[64];
  hd_ascii(s, a, sizeof(a));
  int maxc = maxw / (6 * size);
  if (maxc > 1 && maxc < (int)sizeof(a) && (int)strlen(a) > maxc) { a[maxc - 1] = '.'; a[maxc] = 0; }   // te lang: afkappen met een punt
  tft.setTextFont(1);
  tft.setTextSize(size);
  tft.setTextDatum(datum);
  tft.setTextColor(fg, bg);
  tft.drawString(a, x, y);
}

static void hd_button(int x, int y, int w, int h, const char *label, uint16_t bg = C_BTN, uint16_t fg = C_TEXT) {
  tft.fillRoundRect(x, y, w, h, 6, bg);
  char a[64];
  hd_ascii(label, a, sizeof(a));
  int maxc = (w - 6) / 12;
  if ((int)strlen(a) > maxc && h >= 34) {
    // te lang: over twee regels, gesplitst na het laatste '/' of ' ' dat in de eerste regel past
    int cut = -1;
    for (int i = 1; i < (int)strlen(a) && i <= maxc; i++) if (a[i] == ' ' || a[i - 1] == '/') cut = i;
    if (cut > 0) {
      char second[64];
      strlcpy(second, a + cut + (a[cut] == ' '), sizeof(second));
      a[cut] = 0;
      hd_print(x + w / 2, y + h / 2 - 8, a, fg, bg, 2, MC_DATUM, w - 6);
      hd_print(x + w / 2, y + h / 2 + 9, second, fg, bg, 2, MC_DATUM, w - 6);
      return;
    }
  }
  hd_print(x + w / 2, y + h / 2 + 1, a, fg, bg, 2, MC_DATUM, w - 6);
}

static void hd_bar(const char *left, const char *title, const char *right) {
  tft.fillRect(0, 0, HD_W, HD_BAR, C_BAR);
  int lw = left ? strlen(left) * 12 + 18 : 6;                 // titel begint na de linkerknop
  int rw = right ? strlen(right) * 12 + 12 : 6;
  hd_print(lw, HD_BAR / 2 + 1, title, C_TEXT, C_BAR, 2, ML_DATUM, HD_W - lw - rw);
  if (left) hd_print(6, HD_BAR / 2 + 1, left, C_ON, C_BAR, 2, ML_DATUM, 80);
  if (right) hd_print(HD_W - 6, HD_BAR / 2 + 1, right, C_ON, C_BAR, 2, MR_DATUM, 80);
}

static void hd_clock_text(char *b, size_t n) {
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  if (time_valid()) snprintf(b, n, "%02d:%02d", lt.tm_hour, lt.tm_min);
  else strlcpy(b, "--:--", n);
}

// ---------------------------------------------------------------- schermen

enum { HD_MENU, HD_PAGE, HD_DETAIL };
static byte hdScreen = HD_MENU;
static byte hdPage = 0;          // gekozen pagina
static byte hdScroll = 0;        // welk scherm van de pagina (per 8 tegels)
static byte hdSel = 0;           // tegel van het detailscherm
static bool hdDirect = false;    // pagina met één tegel die meteen zijn detailscherm toont (< gaat dan naar het menu)
static char hdCode[9];           // alarmcode die getypt wordt
static unsigned long hdFlash = 0; // tegel even oplichten na tikken
static int hdFlashTile = -1;

static uint8_t hdTilePos[HD_TILES];  // gemengde pagina: plek van tegel i (schermrij * 2 + kolom)

static void tile_rect(byte i, int &x, int &y, int &w, int &h) {
  byte pos = hd_mixed(hdPages[hdPage]) ? hdTilePos[i] : i;
  w = 154; h = 47;
  x = 4 + (pos % 2) * 158;
  y = HD_BAR + 4 + (pos / 2) * 51;
}

// aantal schermen van de gekozen pagina (tegels: 8 per scherm, gemengd: HD_MIX_ROWS rijen per scherm)
static int hd_screens() {
  HdPage &p = hdPages[hdPage];
  if (hd_mixed(p)) return (p.rowCount + HD_MIX_ROWS - 1) / HD_MIX_ROWS;
  return (p.count + HD_TILES - 1) / HD_TILES;
}

static void hd_draw_tile(byte i, bool force) {
  HdEnt &e = hdEnt[i];
  char st[44];
  hd_state_text(e, st, sizeof(st));
  bool on = e.ok && hd_is_on(e);
  bool flash = hdFlashTile == i && millis() - hdFlash < 400;
  uint32_t h = fnv(st, strlen(st)) ^ fnv(e.name, strlen(e.name)) ^ (on ? 0x55 : 0) ^ (flash ? 0xAA00 : 0);
  if (!force && h == e.shown) return;
  e.shown = h;
  int x, y, w, hh;
  tile_rect(i, x, y, w, hh);
  uint16_t bg = flash ? C_TEXT : on ? C_ON : C_TILE;
  uint16_t fg = (on || flash) ? C_BG : C_TEXT;
  uint16_t fs = (on || flash) ? C_BG : (!e.ok && e.at) ? C_BAD : !strcmp(e.state, "unavailable") ? C_BAD : C_DIM;
  tft.fillRoundRect(x, y, w, hh, 6, bg);
  hd_print(x + 6, y + 13, e.name[0] ? e.name : e.id, fg, bg, 2, ML_DATUM, w - 10);
  hd_print(x + 6, y + 34, st, fs, bg, 2, ML_DATUM, w - 10);
  // kleine markering: tegel met een eigen scherm
  if (hd_has_detail(e))
    tft.fillTriangle(x + w - 10, y + hh - 3, x + w - 3, y + hh - 3, x + w - 3, y + hh - 10, fs);
}

static void hd_load_tiles() {
  HdPage &p = hdPages[hdPage];
  hdEntN = 0;
  if (hd_mixed(p)) {                                           // de tegels in de rijen van dit scherm
    for (byte sr = 0; sr < HD_MIX_ROWS; sr++) {
      int r = hdScroll * HD_MIX_ROWS + sr;
      if (r >= p.rowCount) break;
      HdRow &row = hdRows[p.rowFirst + r];
      if (row.kind) continue;
      for (byte j = 0; j < row.n && hdEntN < HD_TILES; j++) {
        hdTilePos[hdEntN] = sr * 2 + j;
        hd_ent_set(hdEntN++, hdIds[p.first + row.a + j], hdNames[p.first + row.a + j]);
      }
    }
    return;
  }
  for (byte i = 0; i < HD_TILES; i++) {
    int k = hdScroll * HD_TILES + i;
    if (k >= p.count) break;
    hd_ent_set(hdEntN++, hdIds[p.first + k], hdNames[p.first + k]);
  }
}

static void hd_draw_menu() {
  char t[8], right[12];
  hd_clock_text(t, sizeof(t));
  snprintf(right, sizeof(right), "%s", t);
  tft.fillScreen(C_BG);
  hd_bar("< Klok", "Thuis", right);
  if (!hdUrl[0] || !hdToken[0] || !hdPageCount) {
    hd_print(160, 70, "Nog niet ingesteld.", C_TEXT, C_BG, 2, MC_DATUM, 310);
    hd_print(160, 100, "Ga naar de webpagina:", C_DIM, C_BG, 2, MC_DATUM, 310);
    String ip = WiFi.localIP().toString();
    hd_print(160, 125, ip.c_str(), C_ON, C_BG, 2, MC_DATUM, 310);
    hd_print(160, 155, "Systeem >", C_DIM, C_BG, 2, MC_DATUM, 310);
    hd_print(160, 178, "Home Assistant-scherm", C_DIM, C_BG, 2, MC_DATUM, 310);
    hd_print(160, 222, "Tik op < Klok om terug te gaan", C_DIM, C_BG, 1, MC_DATUM, 310);
    return;
  }
  for (byte i = 0; i < hdPageCount; i++) {
    int x = 4 + (i % 2) * 158, y = HD_BAR + 4 + (i / 2) * 41;
    hd_button(x, y, 154, 37, hdPages[i].title);
  }
  if (hdLast != 200 && hdLast != 0) {
    char m[48];
    snprintf(m, sizeof(m), "Home Assistant: %s", hd_error_text(hdLast));
    tft.fillRect(0, HD_H - 14, HD_W, 14, C_BG);
    hd_print(160, HD_H - 7, m, C_BAD, C_BG, 1, MC_DATUM, 316);
  }
}

static void hd_draw_key(byte i, bool lit);

static void hd_draw_page() {
  HdPage &p = hdPages[hdPage];
  int screens = hd_screens();
  char right[12] = "";
  if (screens > 1) snprintf(right, sizeof(right), "%d/%d >", hdScroll + 1, screens);
  tft.fillScreen(C_BG);
  hd_bar("<", p.title, screens > 1 ? right : nullptr);
  for (byte i = 0; i < hdEntN; i++) hd_draw_tile(i, true);
  if (hd_mixed(p)) for (byte i = 0; i < p.keyCount; i++) hd_draw_key(i, false);   // knoppen van dit scherm
}

// ---- detailscherm: knoppen per soort entiteit

static HdBtn hdBtn[16];
static byte hdBtnN = 0;

static void btn_add(int x, int y, int w, int h, char act, const char *label, bool on = false) {
  if (hdBtnN >= 16) return;
  hdBtn[hdBtnN++] = { (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, act, label };
  hd_button(x, y, w, h, label, on ? C_ON : C_BTN, on ? C_BG : C_TEXT);
}

// getallen voor een number-entiteit: stap (standaard 1), aantal decimalen dat bij de stap hoort, tekst
static float hd_num_step(const HdEnt &e) { return (isnan(e.nstep) || e.nstep <= 0) ? 1 : e.nstep; }
static int hd_num_dec(const HdEnt &e) {
  float s = hd_num_step(e);
  int d = 0;
  while (d < 3 && fabsf(s - roundf(s)) > 0.0001f) { s *= 10; d++; }
  return d;
}
static void hd_num_text(float v, int dec, char *b, size_t n, bool comma) {
  snprintf(b, n, "%.*f", dec, v);
  if (comma) for (char *c = b; *c; c++) if (*c == '.') *c = ',';
}

// ---- schuifbalk voor een cover met stand (0 = dicht, 100 = open, zoals in Home Assistant)
#define SL_X 20
#define SL_W 280
#define SL_Y (HD_BAR + 50)
#define SL_H 26
static bool hdDetailPos = false;                               // detailscherm toont nu de schuifbalk

// cover die een stand kan krijgen: SUPPORT_SET_POSITION (4) in supported_features, anders current_position aanwezig
static bool hd_cover_pos(const HdEnt &e) {
  if (!hd_cover(e)) return false;
  if (!isnan(e.feat)) return ((uint32_t)e.feat & 4) != 0;
  return !isnan(e.pos);
}

static void hd_slider_draw(int v) {                            // v = -1: stand onbekend
  int w = v < 0 ? 0 : v * SL_W / 100;
  tft.fillRoundRect(SL_X, SL_Y, SL_W, SL_H, 6, C_BTN);
  if (w > 0) tft.fillRoundRect(SL_X, SL_Y, max(w, 12), SL_H, 6, C_ON);
  if (v >= 0) tft.fillRect(constrain(SL_X + w - 3, SL_X, SL_X + SL_W - 6), SL_Y - 4, 6, SL_H + 8, C_TEXT);
}

static bool hd_slider_hit(int x, int y) {
  return hdScreen == HD_DETAIL && hdDetailPos && y >= SL_Y - 14 && y < SL_Y + SL_H + 12 && x >= SL_X - 20 && x < SL_X + SL_W + 20;
}

static void hd_draw_detail();

static void hd_draw_detail_info() {
  HdEnt &e = hdEnt[hdSel];
  char st[44], line[48];
  if (hd_cover(e) && hd_cover_pos(e) != hdDetailPos) { hd_draw_detail(); return; }   // stand pas nu bekend
  bool alarm = hd_dom(e, "alarm_control_panel");
  tft.fillRect(0, HD_BAR, HD_W, alarm ? 52 : 88, C_BG);       // alleen het deel boven de knoppen
  hd_state_text(e, st, sizeof(st));
  if (hdDetailPos) {                                           // cover met stand: toestand, schuifbalk, Dicht ... Open
    hd_print(160, HD_BAR + 20, st, hd_is_on(e) ? C_ON : C_TEXT, C_BG, 3, MC_DATUM, 310);
    hd_slider_draw(isnan(e.pos) ? -1 : constrain((int)(e.pos + 0.5f), 0, 100));
    hd_print(SL_X, SL_Y + SL_H + 9, "Dicht", C_DIM, C_BG, 1, ML_DATUM, 60);
    hd_print(SL_X + SL_W, SL_Y + SL_H + 9, "Open", C_DIM, C_BG, 1, MR_DATUM, 60);
    return;
  }
  if (hd_climate(e)) {
    snprintf(line, sizeof(line), "Nu %s", isnan(e.ctemp) ? "-" : String(e.ctemp, 1).c_str());
    hd_print(160, HD_BAR + 16, line, C_TEXT, C_BG, 2, MC_DATUM, 310);
    snprintf(line, sizeof(line), "%s", isnan(e.temp) ? "-" : String(e.temp, 1).c_str());
    hd_print(160, HD_BAR + 46, line, C_ON, C_BG, 4, MC_DATUM, 310);
    snprintf(line, sizeof(line), "%s%s%s", hd_tr(e.state), e.extra[0] ? " / " : "", e.extra[0] ? hd_tr(e.extra) : "");
    hd_print(160, HD_BAR + 78, line, C_DIM, C_BG, 2, MC_DATUM, 310);
    return;
  }
  if (hd_number(e)) {                                          // getal: waarde groot, grenzen eronder
    char v[16], lo[16], hi[16];
    int dec = hd_num_dec(e);
    if (e.at && e.state[0] && (isdigit((uint8_t)e.state[0]) || e.state[0] == '-')) hd_num_text(atof(e.state), dec, v, sizeof(v), false);
    else strlcpy(v, e.at ? hd_tr(e.state) : "...", sizeof(v));
    snprintf(line, sizeof(line), "%s%s%s", v, e.unit[0] ? " " : "", e.unit);
    hd_print(160, HD_BAR + 36, line, C_ON, C_BG, 4, MC_DATUM, 310);
    if (!isnan(e.nmin) && !isnan(e.nmax)) {
      hd_num_text(e.nmin, dec, lo, sizeof(lo), false);
      hd_num_text(e.nmax, dec, hi, sizeof(hi), false);
      snprintf(line, sizeof(line), "%s - %s%s%s", lo, hi, e.unit[0] ? " " : "", e.unit);
      hd_print(160, HD_BAR + 74, line, C_DIM, C_BG, 2, MC_DATUM, 310);
    }
    return;
  }
  if (alarm) {
    hd_print(160, HD_BAR + 14, hd_tr(e.state), !strcmp(e.state, "triggered") ? C_BAD : C_ON, C_BG, 2, MC_DATUM, 310);
    char stars[10];
    size_t n = strlen(hdCode);
    for (size_t i = 0; i < n; i++) stars[i] = '*';
    stars[n] = 0;
    snprintf(line, sizeof(line), "Code: %s", n ? stars : "-");
    hd_print(160, HD_BAR + 38, line, C_TEXT, C_BG, 2, MC_DATUM, 310);
    return;
  }
  hd_print(160, HD_BAR + 24, st, hd_is_on(e) ? C_ON : C_TEXT, C_BG, 3, MC_DATUM, 310);
  if (hd_dom(e, "media_player") && !isnan(e.vol)) {
    snprintf(line, sizeof(line), "Volume %d%%", (int)(e.vol * 100 + 0.5f));
    hd_print(160, HD_BAR + 56, line, C_DIM, C_BG, 2, MC_DATUM, 310);
    return;
  }
  if (e.changed) {                                             // infoscherm: sinds wanneer, en de entiteit zelf
    struct tm lt;
    localtime_r(&e.changed, &lt);
    snprintf(line, sizeof(line), "sinds %02d-%02d %02d:%02d", lt.tm_mday, lt.tm_mon + 1, lt.tm_hour, lt.tm_min);
    hd_print(160, HD_BAR + 56, line, C_DIM, C_BG, 2, MC_DATUM, 310);
  }
  hd_print(160, HD_BAR + 78, e.id, C_DIM, C_BG, 1, MC_DATUM, 310);
}

static void hd_draw_detail() {
  HdEnt &e = hdEnt[hdSel];
  tft.fillScreen(C_BG);
  hd_bar("<", e.name[0] ? e.name : e.id, nullptr);
  hdBtnN = 0;
  hdDetailPos = hd_cover_pos(e);
  const int Y1 = 120, Y2 = 180, H = 50;
  if (hd_dom(e, "light")) {
    btn_add(8, Y1, 96, H, 'T', "Aan/uit");
    btn_add(112, Y1, 96, H, '-', "-");
    btn_add(216, Y1, 96, H, '+', "+");
    btn_add(8, Y2, 96, H, '1', "25%");
    btn_add(112, Y2, 96, H, '2', "50%");
    btn_add(216, Y2, 96, H, '3', "100%");
  } else if (hd_cover(e)) {
    btn_add(8, Y1, 96, H, 'C', "Dicht");
    btn_add(112, Y1, 96, H, 'S', "Stop");
    btn_add(216, Y1, 96, H, 'O', "Open");
    if (hdDetailPos) {
      btn_add(8, Y2, 150, H, '-', "- 10%");
      btn_add(162, Y2, 150, H, '+', "+ 10%");
    }
  } else if (hd_climate(e)) {
    btn_add(8, Y1, 150, H, '-', "- 0,5");
    btn_add(162, Y1, 150, H, '+', "+ 0,5");
    btn_add(8, Y2, 150, H, 'F', "Uit");
    btn_add(162, Y2, 150, H, 'N', "Aan");
  } else if (hd_number(e)) {
    static char minus[16], plus[16];                           // labels blijven bestaan (hdBtn bewaart de pointer)
    char st[12];
    hd_num_text(hd_num_step(e), hd_num_dec(e), st, sizeof(st), true);
    snprintf(minus, sizeof(minus), "- %s", st);
    snprintf(plus, sizeof(plus), "+ %s", st);
    btn_add(8, Y1, 150, H, '-', minus);
    btn_add(162, Y1, 150, H, '+', plus);
    if (!isnan(e.nmin) && !isnan(e.nmax)) {
      btn_add(8, Y2, 150, H, 'm', "Min");
      btn_add(162, Y2, 150, H, 'M', "Max");
    }
  } else if (hd_dom(e, "media_player")) {
    btn_add(8, Y1, 96, H, '<', "|<");
    btn_add(112, Y1, 96, H, 'P', "> ||");
    btn_add(216, Y1, 96, H, '>', ">|");
    btn_add(8, Y2, 96, H, '-', "Vol -");
    btn_add(112, Y2, 96, H, 'T', "Aan/uit");
    btn_add(216, Y2, 96, H, '+', "Vol +");
  } else if (hd_dom(e, "lock")) {
    btn_add(8, Y1, 150, H, 'L', "Op slot");
    btn_add(162, Y1, 150, H, 'U', "Openen");
  } else if (hd_dom(e, "alarm_control_panel")) {
    static const char *const KEYS[12] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "C", "0", "<" };
    for (int i = 0; i < 12; i++)
      btn_add(6 + (i % 3) * 58, 84 + (i / 3) * 39, 54, 35, i == 9 ? 'X' : i == 11 ? 'B' : KEYS[i][0], KEYS[i]);
    btn_add(186, 84, 128, 48, 'A', "Afwezig");
    btn_add(186, 136, 128, 48, 'H', "Thuis");
    btn_add(186, 188, 128, 48, 'D', "Uit");
  } else if (hd_dom(e, "counter")) {
    btn_add(8, Y1, 96, H, '-', "- 1");
    btn_add(112, Y1, 96, H, 'R', "Reset");
    btn_add(216, Y1, 96, H, '+', "+ 1");
  } else {                                                     // infoscherm, met de actie van een tik (als die er is)
    HdTap t = hd_tap(e);
    if (t.svc) btn_add(60, Y1 + 20, 200, H, 'T', t.label);
  }
  hd_draw_detail_info();
}

// ---- knoppenpagina: rijen met knoppen, elk een eigen dienst in Home Assistant

static int hd_key_rows() {
  HdPage &p = hdPages[hdPage];
  int rows = 1;
  for (byte i = 0; i < p.keyCount; i++) rows = max(rows, hdKeys[p.keyFirst + i].row + 1);
  return min(rows, HD_KEY_ROWS);
}

static void key_rect(byte i, int &x, int &y, int &w, int &h) {
  HdPage &p = hdPages[hdPage];
  byte row = hdKeys[p.keyFirst + i].row, n = 0, pos = 0;
  for (byte k = 0; k < p.keyCount; k++)
    if (hdKeys[p.keyFirst + k].row == row) { if (k < i) pos++; n++; }
  if (hd_mixed(p)) {                                           // gemengde pagina: rij van dit scherm, hoogte als een tegel
    int sr = -1;
    for (byte s = 0; s < HD_MIX_ROWS; s++) {
      int r = hdScroll * HD_MIX_ROWS + s;
      if (r < p.rowCount && hdRows[p.rowFirst + r].kind == 1 && hdRows[p.rowFirst + r].a == row) { sr = s; break; }
    }
    if (sr < 0) { x = y = -100; w = h = 0; return; }           // staat op een ander scherm
    w = (HD_W - 8 - (n - 1) * 4) / n;
    h = 47;
    x = 4 + pos * (w + 4);
    y = HD_BAR + 4 + sr * 51;
    return;
  }
  if (row >= HD_KEY_ROWS) { x = y = -100; w = h = 0; return; } // past niet op de knoppenpagina
  int rows = hd_key_rows();
  int rh = (HD_H - HD_BAR - 4) / rows;
  int gap = rh >= 40 ? 10 : 4;                                 // grote knoppen: meer ruimte, minder misgetikt
  w = (HD_W - 8 - (n - 1) * gap) / n;
  h = rh - gap;
  x = 4 + pos * (w + gap);
  y = HD_BAR + 4 + row * rh;
}

// symbool in plaats van tekst: [op] [neer] [links] [rechts] [ok] [play] [vorige] [volgende] [aan]
static bool hd_key_icon(const char *l, int cx, int cy, int s, uint16_t c, uint16_t bg) {
  if (l[0] != '[') return false;
  if (!strcmp(l, "[op]"))     { tft.fillTriangle(cx - s, cy + s / 2, cx + s, cy + s / 2, cx, cy - s / 2 - 2, c); return true; }
  if (!strcmp(l, "[neer]"))   { tft.fillTriangle(cx - s, cy - s / 2, cx + s, cy - s / 2, cx, cy + s / 2 + 2, c); return true; }
  if (!strcmp(l, "[links]"))  { tft.fillTriangle(cx + s / 2, cy - s, cx + s / 2, cy + s, cx - s / 2 - 2, cy, c); return true; }
  if (!strcmp(l, "[rechts]")) { tft.fillTriangle(cx - s / 2, cy - s, cx - s / 2, cy + s, cx + s / 2 + 2, cy, c); return true; }
  if (!strcmp(l, "[ok]"))     { tft.fillCircle(cx, cy, s * 2 / 3, c); return true; }
  if (!strcmp(l, "[play]")) {
    tft.fillTriangle(cx - s, cy - s * 2 / 3, cx - s, cy + s * 2 / 3, cx, cy, c);
    tft.fillRect(cx + 3, cy - s * 2 / 3, 3, s * 4 / 3 + 1, c);
    tft.fillRect(cx + 9, cy - s * 2 / 3, 3, s * 4 / 3 + 1, c);
    return true;
  }
  if (!strcmp(l, "[vorige]")) {
    tft.fillRect(cx - s, cy - s * 2 / 3, 3, s * 4 / 3 + 1, c);
    tft.fillTriangle(cx + s, cy - s * 2 / 3, cx + s, cy + s * 2 / 3, cx - s + 3, cy, c);
    return true;
  }
  if (!strcmp(l, "[volgende]")) {
    tft.fillRect(cx + s - 2, cy - s * 2 / 3, 3, s * 4 / 3 + 1, c);
    tft.fillTriangle(cx - s, cy - s * 2 / 3, cx - s, cy + s * 2 / 3, cx + s - 3, cy, c);
    return true;
  }
  if (!strcmp(l, "[aan]")) {
    int r = s * 2 / 3;
    tft.drawCircle(cx, cy + 1, r, c);
    tft.drawCircle(cx, cy + 1, r - 1, c);
    tft.fillRect(cx - 3, cy - r - 1, 7, r, bg);                  // opening bovenin
    tft.fillRect(cx - 1, cy - r - 2, 3, r + 1, c);              // streepje
    return true;
  }
  return false;
}

static void hd_draw_key(byte i, bool lit) {
  HdKey &k = hdKeys[hdPages[hdPage].keyFirst + i];
  if (!k.svc) return;                                          // lege plek
  int x, y, w, h;
  key_rect(i, x, y, w, h);
  if (w <= 0) return;                                          // niet op dit scherm
  uint16_t bg = lit ? C_TEXT : C_BTN, fg = lit ? C_BG : C_TEXT;
  tft.fillRoundRect(x, y, w, h, 6, bg);
  int s = min(w, h) / 3;
  if (s > 16) s = 16;
  if (hd_key_icon(k.label, x + w / 2, y + h / 2, s, fg, bg)) return;
  char a[40];
  hd_ascii(k.label, a, sizeof(a));
  byte size = ((int)strlen(a) * 18 <= w - 8 && h >= 36) ? 3 : ((int)strlen(a) * 12 <= w - 6 && h >= 18) ? 2 : 1;   // zo groot als past
  hd_print(x + w / 2, y + h / 2 + 1, a, fg, bg, size, MC_DATUM, w - 4);
  if (k.hsvc) tft.fillTriangle(x + w - 8, y + h - 3, x + w - 3, y + h - 3, x + w - 3, y + h - 8, lit ? C_BG : C_DIM);   // heeft lang indrukken
}

// knoppenpagina's die direct na elkaar in de lijst staan horen bij elkaar: rechtsboven "1/2 >" bladert
static void hd_key_chain(byte &first, byte &n) {
  first = hdPage;
  while (first > 0 && hd_keys_only(hdPages[first - 1])) first--;
  n = 0;
  while (first + n < hdPageCount && hd_keys_only(hdPages[first + n])) n++;
}

static void hd_draw_keys() {
  HdPage &p = hdPages[hdPage];
  byte first, n;
  hd_key_chain(first, n);
  char right[12];
  snprintf(right, sizeof(right), "%d/%d >", hdPage - first + 1, n);
  tft.fillScreen(C_BG);
  hd_bar("<", p.title, n > 1 ? right : nullptr);
  for (byte i = 0; i < p.keyCount; i++) hd_draw_key(i, false);
}

static void hd_json_add(String &body, const char *data) {     // de inhoud van {...} achter de rest plakken
  if (!data || !*data) return;
  String d = data;
  d.trim();
  if (d.startsWith("{") && d.endsWith("}")) d = d.substring(1, d.length() - 1);
  d.trim();
  if (d.length()) { if (body.length() > 1) body += ","; body += d; }
}

// dienst aanroepen: "remote.send_command", entiteit (mag leeg), data als JSON-object (mag leeg; eerst die
// van de standaard-regel, dan die van de knop: bij dezelfde naam telt die van de knop)
static int hd_call_service(const char *svc, const char *ent, const char *pdata, const char *data, const char *over = nullptr) {
  char path[96];
  const char *dot = strchr(svc, '.');
  if (!dot) return -1;
  snprintf(path, sizeof(path), "/api/services/%.*s/%s", (int)(dot - svc), svc, dot + 1);
  String body = "{";
  if (ent && *ent) { body += "\"entity_id\":\""; body += ent; body += "\""; }
  hd_json_add(body, pdata);
  hd_json_add(body, data);
  hd_json_add(body, over);                                     // telt het laatst (dezelfde sleutel: deze wint)
  body += "}";
  int code = hd_request(path, body.c_str(), nullptr, true);
  Serial.printf("hd: knop %s %s -> %d\n", path, body.c_str(), code);
  return code;
}

// Keuzelijst (select/input_select.select_option) gaf 400: meestal bestaat de optie niet precies zo. Home
// Assistant toont in de app vaak een vertaalde naam, maar de dienst wil de echte waarde uit "options".
// Opties ophalen: verschilt alleen hoofdletters of spaties, dan nog een keer met de echte waarde; anders de
// opties op het scherm zetten, zodat je ziet wat je in de lijst moet zetten.
static int hd_option_retry(const char *svc, const char *ent, const char *pdata, const char *data, int code, String &list) {
  if (code != 400 || !ent || !*ent || !svc || !strstr(svc, ".select_option")) return code;
  char want[48] = "";
  if (!(data && js_str(data, "option", want, sizeof(want))) && !(pdata && js_str(pdata, "option", want, sizeof(want)))) return code;
  char path[96];
  snprintf(path, sizeof(path), "/api/states/%s", ent);
  String r;
  if (hd_request(path, nullptr, &r, true) != 200) return code;
  const char *p = strstr(r.c_str(), "\"options\":[");
  if (!p) return code;
  p += 11;
  char opt[48], hit[48] = "";
  String w = want; w.trim();
  while (*p && *p != ']') {                                    // ["a","b",...]
    while (*p == ' ' || *p == ',') p++;
    if (*p != '"') break;
    size_t k = 0;
    for (p++; *p && *p != '"'; p++) {
      if (*p == '\\' && p[1]) p++;
      if (k + 1 < sizeof(opt)) opt[k++] = *p;
    }
    opt[k] = 0;
    if (*p == '"') p++;
    if (list.length()) list += ", ";
    list += opt;
    if (!hit[0] && w.equalsIgnoreCase(opt)) strlcpy(hit, opt, sizeof(hit));
  }
  Serial.printf("hd: optie \"%s\", mogelijk: %s\n", want, list.c_str());
  if (!hit[0] || !strcmp(hit, want)) return code;
  String over = "{\"option\":\"";
  for (const char *c = hit; *c; c++) { if (*c == '"' || *c == '\\') over += '\\'; over += *c; }
  over += "\"}";
  list = "";
  return hd_call_service(svc, ent, pdata, data, over.c_str());
}

static void hd_draw();

// melding over de knoppen heen, tot een tik of 8 s; daarna de knoppen weer
static void hd_key_popup(const char *title, const String &text) {
  tft.fillRect(0, HD_BAR, HD_W, HD_H - HD_BAR, C_BG);
  hd_print(HD_W / 2, HD_BAR + 14, title, C_BAD, C_BG, 2, TC_DATUM, HD_W - 8);
  char a[400];
  hd_ascii(text.c_str(), a, sizeof(a));
  int y = HD_BAR + 44, len = strlen(a), pos = 0;
  const int per = (HD_W - 8) / 6;                              // tekens per regel (grootte 1)
  while (pos < len && y < HD_H - 10) {                         // afbreken bij een spatie
    int n = len - pos;
    if (n > per) { n = per; while (n > 10 && a[pos + n] != ' ') n--; if (a[pos + n] != ' ') n = per; }
    char line[60];
    memcpy(line, a + pos, n); line[n] = 0;
    hd_print(4, y, line, C_TEXT, C_BG, 1, TL_DATUM, HD_W - 8);
    pos += n;
    while (a[pos] == ' ') pos++;
    y += 12;
  }
  while (touchPanel.touched()) { get_time(); delay(10); }
  for (unsigned long t0 = millis(); millis() - t0 < 8000 && !touchPanel.touched(); ) { get_time(); delay(10); }
  for (unsigned long up = millis(); millis() - up < 100; ) { if (touchPanel.touched()) up = millis(); delay(5); }
  hd_draw();
}

static void hd_key_press(byte i, bool longPress) {
  HdKey &k = hdKeys[hdPages[hdPage].keyFirst + i];
  hd_draw_key(i, true);                                        // even laten zien dat de tik er is
  bool hold = longPress && k.hsvc;
  const char *svc = hold ? k.hsvc : k.svc, *ent = hold ? k.hent : k.ent;
  const char *pdata = hold ? k.hpdata : k.pdata, *data = hold ? k.hdata : k.data;
  int code = hd_call_service(svc, ent, pdata, data);
  String opts;
  code = hd_option_retry(svc, ent, pdata, data, code, opts);
  if (code == 400 && opts.length()) {
    hd_key_popup("Optie bestaat niet", String("Home Assistant kent deze optie niet voor ") + ent +
                 ". Zet in de lijst een van deze waarden achter \"option\": " + opts);
    return;
  }
  hd_draw_key(i, false);
  tft.fillRect(30, 0, HD_W - 30 - 84, HD_BAR, C_BAR);          // titelbalk: titel of foutmelding
  if (code == 200) hd_print(30, HD_BAR / 2 + 1, hdPages[hdPage].title, C_TEXT, C_BAR, 2, ML_DATUM, HD_W - 30 - 90);
  else hd_print(30, HD_BAR / 2 + 1, hd_error_text(code), C_BAD, C_BAR, 2, ML_DATUM, HD_W - 30 - 90);
}

static void hd_draw() {
  if (hdScreen == HD_MENU) hd_draw_menu();
  else if (hdScreen == HD_PAGE && hd_keys_only(hdPages[hdPage])) hd_draw_keys();
  else if (hdScreen == HD_PAGE) hd_draw_page();
  else hd_draw_detail();
}

// ---------------------------------------------------------------- acties

static void hd_call(const HdEnt &e, const char *domain, const char *service, const char *extra = nullptr) {
  char path[80], body[160];
  snprintf(path, sizeof(path), "/api/services/%s/%s", domain, service);
  snprintf(body, sizeof(body), "{\"entity_id\":\"%s\"%s%s}", e.id, extra ? "," : "", extra ? extra : "");
  int code = hd_request(path, body, nullptr, true);
  Serial.printf("hd: %s.%s %s -> %d\n", domain, service, e.id, code);
}

static void hd_dom_name(const HdEnt &e, char *d, size_t n) {
  const char *dot = strchr(e.id, '.');
  size_t k = dot ? (size_t)(dot - e.id) : 0;
  if (k >= n) k = n - 1;
  memcpy(d, e.id, k);
  d[k] = 0;
}

// tik op een tegel
static void hd_tile_tap(byte i, bool longPress) {
  HdEnt &e = hdEnt[i];
  char d[24];
  hd_dom_name(e, d, sizeof(d));
  HdTap t = hd_tap(e);
  // eigen scherm; lamp alleen bij lang indrukken. Lang indrukken op een andere tegel, of een tik op een tegel
  // zonder actie (sensor, onbekende soort): infoscherm met toestand, sinds wanneer en de entiteit.
  bool detail = (hd_has_detail(e) && !hd_dom(e, "light")) || longPress || !t.svc;
  if (detail) {
    hdSel = i; hdCode[0] = 0; hdScreen = HD_DETAIL;
    hd_draw();
    return;
  }
  hdFlashTile = i; hdFlash = millis();
  hd_draw_tile(i, false);
  hd_call(e, t.dom ? t.dom : d, t.svc);
  e.at = millis() - HD_POLL_MS + 300;      // zo meteen opnieuw ophalen
}

// cover naar een stand sturen (0-100), meteen tonen
static void hd_cover_set(HdEnt &e, int v) {
  char x[24];
  snprintf(x, sizeof(x), "\"position\":%d", v);
  e.pos = v;
  hd_draw_detail_info();
  bool valve = hd_dom(e, "valve");
  hd_call(e, valve ? "valve" : "cover", valve ? "set_valve_position" : "set_cover_position", x);
  e.at = millis() - HD_POLL_MS + 400;
}

// slepen over de schuifbalk: de waarde loopt mee, pas bij loslaten gaat de opdracht naar Home Assistant
static void hd_slider_drag() {
  HdEnt &e = hdEnt[hdSel];
  int v = -1;
  for (unsigned long seen = millis(); millis() - seen <= 60; ) {    // 60 ms niets = los (de touch valt soms even weg)
    get_time();
    if (touchPanel.touched()) {
      TS_Point p = touchPanel.getPoint();
      if (p.z >= TOUCH_MIN_Z) {
        seen = millis();
        int nv = constrain(((tc_x(p.x) - SL_X) * 100 + SL_W / 2) / SL_W, 0, 100);
        if (nv != v) {
          v = nv;
          char t[12];
          snprintf(t, sizeof(t), "%d%%", v);
          tft.fillRect(0, HD_BAR, HD_W, SL_Y - 14 - HD_BAR, C_BG);
          hd_print(160, HD_BAR + 20, t, C_TEXT, C_BG, 3, MC_DATUM, 310);
          hd_slider_draw(v);
        }
      }
    }
    delay(5);
  }
  if (v >= 0) hd_cover_set(e, v);
}

static void hd_detail_action(char act) {
  HdEnt &e = hdEnt[hdSel];
  char x[48];
  if (hd_dom(e, "light")) {
    int pct = isnan(e.bri) || strcmp(e.state, "on") ? 0 : (int)(e.bri * 100 / 255 + 0.5f);
    if (act == 'T') hd_call(e, "light", "toggle");
    else {
      if (act == '-') pct -= 20; else if (act == '+') pct += 20;
      else if (act == '1') pct = 25; else if (act == '2') pct = 50; else pct = 100;
      pct = constrain(pct, 1, 100);
      snprintf(x, sizeof(x), "\"brightness_pct\":%d", pct);
      hd_call(e, "light", "turn_on", x);
      e.bri = pct * 255 / 100.0f;
    }
  } else if (hd_cover(e) && (act == '-' || act == '+')) {   // cover of klep met stand: 10% erbij of eraf
    int v = isnan(e.pos) ? 0 : (int)(e.pos + 0.5f);
    hd_cover_set(e, constrain(v + (act == '+' ? 10 : -10), 0, 100));
    return;
  } else if (hd_dom(e, "cover")) {
    hd_call(e, "cover", act == 'O' ? "open_cover" : act == 'C' ? "close_cover" : "stop_cover");
  } else if (hd_dom(e, "valve")) {
    hd_call(e, "valve", act == 'O' ? "open_valve" : act == 'C' ? "close_valve" : "stop_valve");
  } else if (hd_climate(e)) {
    char dn[16];
    hd_dom_name(e, dn, sizeof(dn));
    if (act == '-' || act == '+') {
      float t = isnan(e.temp) ? 20 : e.temp;
      t += act == '+' ? 0.5f : -0.5f;
      snprintf(x, sizeof(x), "\"temperature\":%.1f", t);
      e.temp = t;                          // meteen tonen
      hd_draw_detail_info();
      hd_call(e, dn, "set_temperature", x);
    } else hd_call(e, dn, act == 'F' ? "turn_off" : "turn_on");
  } else if (hd_number(e)) {
    float step = hd_num_step(e), v = atof(e.state);
    if (!(isdigit((uint8_t)e.state[0]) || e.state[0] == '-')) v = isnan(e.nmin) ? 0 : e.nmin;
    if (act == 'm') v = e.nmin;
    else if (act == 'M') v = e.nmax;
    else {
      v += act == '+' ? step : -step;
      float base = isnan(e.nmin) ? 0 : e.nmin;                 // op de stappen van Home Assistant houden
      v = base + roundf((v - base) / step) * step;
    }
    if (!isnan(e.nmin) && v < e.nmin) v = e.nmin;
    if (!isnan(e.nmax) && v > e.nmax) v = e.nmax;
    char d[16], val[16];
    hd_num_text(v, hd_num_dec(e), val, sizeof(val), false);
    snprintf(x, sizeof(x), "\"value\":%s", val);
    strlcpy(e.state, val, sizeof(e.state));                    // meteen tonen
    hd_draw_detail_info();
    hd_dom_name(e, d, sizeof(d));
    hd_call(e, d, "set_value", x);
  } else if (hd_dom(e, "media_player")) {
    const char *s = act == '<' ? "media_previous_track" : act == '>' ? "media_next_track" : act == 'P' ? "media_play_pause" :
                    act == '-' ? "volume_down" : act == '+' ? "volume_up" : "toggle";
    hd_call(e, "media_player", s);
  } else if (hd_dom(e, "lock")) {
    hd_call(e, "lock", act == 'L' ? "lock" : "unlock");
  } else if (hd_dom(e, "counter")) {
    hd_call(e, "counter", act == '-' ? "decrement" : act == '+' ? "increment" : "reset");
  } else if (act == 'T') {                                     // infoscherm: de actie van een tik
    HdTap t = hd_tap(e);
    char d[24];
    hd_dom_name(e, d, sizeof(d));
    if (t.svc) hd_call(e, t.dom ? t.dom : d, t.svc);
  } else if (hd_dom(e, "alarm_control_panel")) {
    size_t n = strlen(hdCode);
    if (act >= '0' && act <= '9') { if (n < 8) { hdCode[n] = act; hdCode[n + 1] = 0; } }
    else if (act == 'X') hdCode[0] = 0;
    else if (act == 'B') { if (n) hdCode[n - 1] = 0; }
    else {
      if (hdCode[0]) snprintf(x, sizeof(x), "\"code\":\"%s\"", hdCode); else x[0] = 0;
      hd_call(e, "alarm_control_panel", act == 'A' ? "alarm_arm_away" : act == 'H' ? "alarm_arm_home" : "alarm_disarm",
              x[0] ? x : nullptr);
      hdCode[0] = 0;
    }
    hd_draw_detail_info();
    if (act != 'A' && act != 'H' && act != 'D') return;
  }
  e.at = millis() - HD_POLL_MS + 400;
}

// ---------------------------------------------------------------- aanraken

// 0 = niets, 1 = tik (bij loslaten), 2 = lang ingedrukt (meteen na HD_LONG_MS)
static bool hdTouchDown = false;                               // hd_touch ziet nu een vinger
static byte hd_touch(int &tx, int &ty) {
  bool &down = hdTouchDown;
  static bool longDone = false;
  static unsigned long t0 = 0, seen = 0;
  static int sx = 0, sy = 0;
  if (touchPanel.touched()) {
    TS_Point p = touchPanel.getPoint();
    if (p.z >= TOUCH_MIN_Z) {
      int x = tc_x(p.x), y = tc_y(p.y);                     // met de kalibratie (cyd_display.h)
      seen = millis();
      if (!down) {
        down = true; longDone = false; t0 = seen; sx = x; sy = y;
        Serial.printf("hd: tik %d,%d (ruw %d,%d)\n", x, y, p.x, p.y);
      } else if (!longDone && seen - t0 >= HD_LONG_MS) {
        longDone = true; tx = sx; ty = sy;
        return 2;
      }
      return 0;
    }
  }
  if (down && millis() - seen > 60) {            // pas na 60 ms "los": de touch valt soms even weg
    down = false;
    if (!longDone) { tx = sx; ty = sy; return 1; }
  }
  return 0;
}

static bool in_rect(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }

// geeft false als het scherm dicht moet
static bool hd_handle_touch(byte ev, int x, int y) {
  if (hdScreen == HD_MENU) {
    if (ev != 1) return true;
    if (y < HD_BAR && x < 110) return false;                    // "< Klok"
    for (byte i = 0; i < hdPageCount; i++) {
      int bx = 4 + (i % 2) * 158, by = HD_BAR + 4 + (i / 2) * 41;
      if (in_rect(x, y, bx, by, 154, 37)) {
        hdPage = i; hdScroll = 0; hdScreen = HD_PAGE; hdDirect = false;
        if (hd_keys_only(hdPages[i])) hdEntN = 0;              // knoppenpagina: geen toestanden ophalen
        else hd_load_tiles();
        // pagina met maar één tegel, zonder knoppen, waarvan een tik het detailscherm opent (thermostaat, getal,
        // gordijn, ...): dat scherm meteen tonen, zonder tussentegel. Lampen niet: daar is een tik aan/uit.
        HdPage &p = hdPages[i];
        if (p.count == 1 && !p.keyCount && hdEntN == 1 && hd_has_detail(hdEnt[0]) && !hd_dom(hdEnt[0], "light")) {
          hdSel = 0; hdCode[0] = 0; hdScreen = HD_DETAIL; hdDirect = true;
        }
        hd_draw();
        return true;
      }
    }
    return true;
  }
  if (hdScreen == HD_PAGE) {
    if (y < HD_BAR) {
      if (ev != 1) return true;
      if (x < 80) { hdScreen = HD_MENU; hdEntN = 0; hd_draw(); }
      else if (x > 230 && hd_keys_only(hdPages[hdPage])) {      // volgende knoppenpagina
        byte first, n;
        hd_key_chain(first, n);
        if (n > 1) { hdPage = first + (hdPage - first + 1) % n; hd_draw(); }
      }
      else if (x > 230) {
        int screens = hd_screens();
        if (screens > 1) { hdScroll = (hdScroll + 1) % screens; hd_load_tiles(); hd_draw(); }
      }
      return true;
    }
    if (hdPages[hdPage].keyCount) {                            // knoppen (knoppenpagina of gemengde pagina)
      for (byte i = 0; i < hdPages[hdPage].keyCount; i++) {
        int kx, ky, kw, kh;
        key_rect(i, kx, ky, kw, kh);
        if (hdKeys[hdPages[hdPage].keyFirst + i].svc && in_rect(x, y, kx, ky, kw, kh)) { hd_key_press(i, ev == 2); return true; }
      }
      if (hd_keys_only(hdPages[hdPage])) return true;
    }
    for (byte i = 0; i < hdEntN; i++) {
      int tx, ty, tw, th;
      tile_rect(i, tx, ty, tw, th);
      if (in_rect(x, y, tx, ty, tw, th + 4)) { hd_tile_tap(i, ev == 2); return true; }
    }
    return true;
  }
  // detail
  if (ev != 1) return true;
  if (y < HD_BAR && x < 110) {
    if (hdDirect) { hdScreen = HD_MENU; hdEntN = 0; hdDirect = false; }   // er is geen tegelpagina: terug naar het menu
    else hdScreen = HD_PAGE;
    hd_draw();
    return true;
  }
  for (byte i = 0; i < hdBtnN; i++) {
    HdBtn &b = hdBtn[i];
    if (in_rect(x, y, b.x, b.y, b.w, b.h)) {
      tft.drawRoundRect(b.x, b.y, b.w, b.h, 6, C_TEXT);     // even laten zien dat de tik er is
      hd_detail_action(b.act);
      tft.drawRoundRect(b.x, b.y, b.w, b.h, 6, C_BTN);
      return true;
    }
  }
  return true;
}

// ---------------------------------------------------------------- het scherm zelf

// BOOT-knop: los na kort indrukken (in het Home Assistant-scherm: terug naar de klok)
static bool hd_boot_click() {
  static bool was = false;
  static unsigned long t = 0;
  bool now = boot_button_pressed();
  bool click = false;
  if (now && !was) t = millis();
  if (!now && was) { unsigned long d = millis() - t; click = d > 30 && d < 3000; }
  was = now;
  return click;
}

static void hd_run() {
  Serial.printf("hd: scherm open, heap %u\n", ESP.getFreeHeap());
  hdActive = true;
  cyd_backlight();
  hdScreen = HD_MENU;
  hdLast = 0;
  hd_draw();
  if (hdUrl[0] && hdToken[0] && hdPageCount) {                 // verbinding meteen testen, voor de melding onderaan
    hd_test();
    if (hdLast != 200) hd_draw();
  }
  // geopend met lang aanraken: eerst de vinger los, anders telt het loslaten als tik op het menu
  for (unsigned long up = millis(); millis() - up < 100; ) {
    if (touchPanel.touched()) up = millis();
    get_time();
    delay(5);
  }
  hd_boot_click();                                             // BOOT-toestand bijwerken
  unsigned long lastTouch = millis(), lastBar = 0, nextFetch = 0;
  int lastMin = -1;
  while (true) {
    get_time();                                                // webpagina, MQTT, NTP blijven lopen
    if (hd_boot_click()) break;
    if (alarmOn) break;                                        // timer is om: terug naar de klok
    int x, y;
    if (!hdTouchDown && hdScreen == HD_DETAIL && hdDetailPos && touchPanel.touched()) {   // schuifbalk: slepen
      TS_Point p = touchPanel.getPoint();
      if (p.z >= TOUCH_MIN_Z && hd_slider_hit(tc_x(p.x), tc_y(p.y))) { hd_slider_drag(); lastTouch = millis(); continue; }
    }
    byte ev = hd_touch(x, y);
    if (ev) {
      lastTouch = millis();
      if (!hd_handle_touch(ev, x, y)) break;
    }
    if (hdTimeout && millis() - lastTouch > hdTimeout * 1000UL) break;   // time-out (0 = uit)
    // tijd in de balk van het menu
    if (hdScreen == HD_MENU && millis() - lastBar > 1000) {
      lastBar = millis();
      if (rtc[1] != lastMin) {
        lastMin = rtc[1];
        char t[8];
        hd_clock_text(t, sizeof(t));
        tft.fillRect(HD_W - 80, 0, 80, HD_BAR, C_BAR);
        hd_print(HD_W - 6, HD_BAR / 2 + 1, t, C_ON, C_BAR, 2, MR_DATUM, 80);
      }
    }
    // toestand ophalen: per keer een entiteit, zodat tikken tussendoor blijft werken
    if (hdScreen != HD_MENU && hdEntN && millis() >= nextFetch) {
      int pick = -1;
      if (hdScreen == HD_DETAIL) { if (!hdEnt[hdSel].at || millis() - hdEnt[hdSel].at >= HD_POLL_MS) pick = hdSel; }
      else for (byte i = 0; i < hdEntN; i++) {
        if (!hdEnt[i].at) { pick = i; break; }
        if (pick < 0 && millis() - hdEnt[i].at >= HD_POLL_MS) pick = i;
      }
      if (pick >= 0) {
        bool first = !hdEnt[pick].at;
        hd_fetch(pick);
        if (hdScreen == HD_PAGE) hd_draw_tile(pick, false);
        else if (pick == hdSel && first) hd_draw_detail();       // meteen geopend: naam, knoppen en grenzen nu pas bekend
        else if (pick == hdSel) hd_draw_detail_info();
        nextFetch = millis() + 60;
      }
    }
    if (hdScreen == HD_PAGE && hdFlashTile >= 0 && millis() - hdFlash > 400) {
      byte t = hdFlashTile;
      hdFlashTile = -1;
      if (t < hdEntN) hd_draw_tile(t, false);
    }
    delay(5);
  }
  // terug naar de klok: wachten tot de vinger los is, anders ziet de klok een knop A of B
  while (touchPanel.touched() || boot_button_pressed()) { get_time(); delay(10); }
  hdActive = false;
  hdHttp.end();
  cyd_backlight();
  cyd_redraw_all();
  for (byte d = 0; d < NUM_DISPLAYS; d++)                      // het beeld van de klok meteen bijwerken
    for (byte i = 0; i < 96; i++) ht1632_senddata(d, i, ht1632_shadowram[96 * d + i] & 0x0F);
  Serial.println(F("hd: scherm dicht"));
}

// ---------------------------------------------------------------- kalibratie van de touch

// Kalibratiescherm: vier kruisjes (linksboven, rechtsboven, rechtsonder, linksonder), elk aantikken. Uit de ruwe
// waarden volgen de randen van het scherm (ook als links/rechts of boven/onder omgedraaid zijn). 30 s niets
// aanraken = stoppen zonder iets te veranderen. Klopt de meting niet, dan blijft de oude kalibratie staan.
#define TC_M 20                                                // kruisjes zo ver van de rand
static void tc_cross(int x, int y, uint16_t c) {
  tft.drawFastHLine(x - 10, y, 21, c);
  tft.drawFastVLine(x, y - 10, 21, c);
  tft.drawCircle(x, y, 4, c);
}

static void tc_message(const char *a, const char *b, uint16_t fg) {
  tft.fillScreen(C_BG);
  hd_print(HD_W / 2, HD_H / 2 - 12, a, fg, C_BG, 2, MC_DATUM, HD_W);
  if (b) hd_print(HD_W / 2, HD_H / 2 + 14, b, C_TEXT, C_BG, 1, MC_DATUM, HD_W);
}

// wachten tot de vinger los is (true) of tot de time-out (false)
static bool tc_wait_up(unsigned long &last) {
  for (unsigned long up = millis(); millis() - up < 150; ) {
    if (touchPanel.touched()) up = millis();
    get_time();
    (delay)(5);
    if (millis() - last > 30000UL) return false;
  }
  return true;
}

static void tc_run() {
  Serial.println(F("touch: kalibreren"));
  hdActive = true;                                             // touch niet naar de klok, geen lang aanraken
  cyd_backlight();
  static const int px[4] = { TC_M, HD_W - 1 - TC_M, HD_W - 1 - TC_M, TC_M };
  static const int py[4] = { TC_M, TC_M, HD_H - 1 - TC_M, HD_H - 1 - TC_M };
  long rx[4], ry[4];
  unsigned long last = millis();
  bool ok = true;
  for (byte i = 0; i < 4 && ok; i++) {
    tft.fillScreen(C_BG);
    hd_print(HD_W / 2, HD_H / 2 - 10, "Kalibreren", C_TEXT, C_BG, 2, MC_DATUM, HD_W);
    char t[40];
    snprintf(t, sizeof(t), "Tik precies op het kruisje (%d/4)", i + 1);
    hd_print(HD_W / 2, HD_H / 2 + 14, t, C_TEXT, C_BG, 1, MC_DATUM, HD_W);
    tc_cross(px[i], py[i], 0xFFE0);
    if (!tc_wait_up(last)) { ok = false; break; }
    long sx = 0, sy = 0;
    int n = 0;
    while (n < 16) {                                           // 16 metingen terwijl de vinger erop staat
      get_time();
      if (millis() - last > 30000UL) { ok = false; break; }
      if (touchPanel.touched()) {
        TS_Point p = touchPanel.getPoint();
        if (p.z >= TOUCH_MIN_Z) { sx += p.x; sy += p.y; n++; last = millis(); }
      } else if (n) { n = 0; sx = sy = 0; }                    // te kort: opnieuw
      (delay)(10);
    }
    if (!ok) break;
    rx[i] = sx / n; ry[i] = sy / n;
    Serial.printf("touch: punt %d (%d,%d) ruw %ld,%ld\n", i + 1, px[i], py[i], rx[i], ry[i]);
    tc_cross(px[i], py[i], 0x07E0);
    if (!tc_wait_up(last)) ok = false;
  }
  const char *res = nullptr;
  if (!ok) res = "Gestopt";
  else {
    // ruwe waarde links (x = TC_M) en rechts, boven en onder: gemiddelde van twee punten
    long xl = (rx[0] + rx[3]) / 2, xr = (rx[1] + rx[2]) / 2, yt = (ry[0] + ry[1]) / 2, yb = (ry[2] + ry[3]) / 2;
    // x moet vooral met links/rechts veranderen en y met boven/onder (anders zijn de assen verwisseld of mis getikt)
    if (labs(xr - xl) < 1500 || labs(yb - yt) < 1000 || labs(xr - xl) < 4 * labs((rx[0] + rx[1]) - (rx[2] + rx[3])) / 2 ||
        labs(yb - yt) < 4 * labs((ry[0] + ry[3]) - (ry[1] + ry[2])) / 2) res = "Mislukt";
    else {
      float kx = (float)(xr - xl) / (HD_W - 1 - 2 * TC_M), ky = (float)(yb - yt) / (HD_H - 1 - 2 * TC_M);
      int x0 = lroundf(xl - kx * TC_M), x1 = lroundf(xl + kx * (HD_W - TC_M)), y0 = lroundf(yt - ky * TC_M), y1 = lroundf(yt + ky * (HD_H - TC_M));
      char s[40];
      snprintf(s, sizeof(s), "%d %d %d %d\n", x0, x1, y0, y1);
      if (!hd_write_file(TC_FILE, s)) res = "Opslaan mislukt";
      else { tcX0 = x0; tcX1 = x1; tcY0 = y0; tcY1 = y1; tcCal = true; Serial.printf("touch: kalibratie %s", s); }
    }
  }
  if (res) tc_message(res, "De oude instelling blijft.", 0xF800);
  else tc_message("OK", "Kalibratie opgeslagen.", 0x07E0);
  unsigned long shown = millis();
  while (millis() - shown < 1500) { get_time(); (delay)(10); }
  while (touchPanel.touched()) { get_time(); (delay)(10); }
  hdActive = false;
  cyd_backlight();
  cyd_redraw_all();
  for (byte d = 0; d < NUM_DISPLAYS; d++)                      // het beeld van de klok terug
    for (byte i = 0; i < 96; i++) ht1632_senddata(d, i, ht1632_shadowram[96 * d + i] & 0x0F);
}

// delay() in de sketch (zie pongclock_esp8266.ino): in stukjes van 10 ms wachten en tussendoor kijken
// of het scherm lang wordt aangeraakt of de BOOT-knop is ingedrukt
void cyd_delay(uint32_t ms) {
  if (ms < 10 || !hdReady) { (delay)(ms); return; }
  unsigned long start = millis();
  while (true) {
    unsigned long done = millis() - start;
    if (done >= ms) break;
    unsigned long left = ms - done;
    (delay)(left > 10 ? 10 : left);
    hd_service();
  }
}

// ---------------------------------------------------------------- helderheid met de BOOT-knop

// Net als "Licht" in het instellingenmenu: bovenin "Licht", daaronder een balk die meeloopt met de
// helderheid (0-15). Zolang je de BOOT-knop vasthoudt loopt de helderheid van laag naar hoog (na 15 weer
// vanaf 0); laat je los, dan blijft hij op die stand staan. Even later (HELDER_SHOW_MS) verdwijnt de balk,
// wordt de helderheid opgeslagen en staat de klok er weer.
static bool helderActive = false;
static bool helderNight = false;                               // gedimde slaapperiode: balk = dim-helderheid

static void helder_draw() {
  cls();
  const char *text = helderNight ? "Dim" : "Licht";
  for (byte i = 0; text[i]; i++) ht1632_putchar((i * 6) + 6, 0, text[i]);
  levelbar(1, 8, brightness * 3, 6);                           // zelfde balk als in het instellingenmenu
  ht1632_sendcmd(0, HT1632_CMD_PWM + brightness);               // meteen zien hoe licht het wordt
  ht1632_sendcmd(1, HT1632_CMD_PWM + brightness);
}

static void helder_run() {
  helderActive = true;
  static byte saved[NUM_DISPLAYS * 96];                        // beeld van de klok, om terug te zetten
  memcpy(saved, ht1632_shadowram, sizeof(saved));
  byte before = brightness;
  helderNight = bright_night();
  brightPreview = true;                                        // ook het zelfherstel elke seconde toont de balk
  brightness = 0;                                              // van laag naar hoog
  helder_draw();
  unsigned long nextStep = millis() + HELDER_STEP_MS, released = 0;
  while (true) {
    get_time();                                                // webpagina, MQTT, NTP blijven lopen
    if (alarmOn) break;                                        // timer is om: de klok gaat voor
    if (boot_button_pressed()) {
      released = 0;
      if ((long)(millis() - nextStep) >= 0) {
        nextStep = millis() + HELDER_STEP_MS;
        brightness = (brightness >= 15) ? 0 : brightness + 1;
        helder_draw();
      }
    } else {
      if (!released) released = millis();
      if (millis() - released >= HELDER_SHOW_MS) break;
    }
    delay(10);
  }
  memcpy(ht1632_shadowram, saved, sizeof(saved));              // klok terug zoals hij was
  for (byte d = 0; d < NUM_DISPLAYS; d++)
    for (byte i = 0; i < 96; i++) ht1632_senddata(d, i, ht1632_shadowram[96 * d + i] & 0x0F);
  brightPreview = false;
  if (helderNight) {                                           // gedimde slaapperiode: dim-helderheid opslaan
    byte set = brightness;
    brightness = before;
    if (ex.dimLevel != set) { ex.dimLevel = set; settings_save(); }
    Serial.printf("dim-helderheid: %d\n", ex.dimLevel);
  } else {
    if (brightness != before) apply_brightness(brightness);    // opslaan
    Serial.printf("helderheid: %d\n", brightness);
  }
  ht1632_sendcmd(0, HT1632_CMD_PWM + eff_brightness());
  ht1632_sendcmd(1, HT1632_CMD_PWM + eff_brightness());
  helderActive = false;
}

// vanuit get_time() en elke delay(): de gebaren "Home Assistant-scherm" en "Timer stoppen" (zie touch_update()),
// en de BOOT-knop toont de
// helderheid (die niet in een menu of tijdens de timer: daar doet de BOOT-knop niets).
// Niet midden in de webpagina of MQTT (netBusy), en alleen vanuit de hoofdlus (niet uit een andere taak).
void hd_service() {
  if (!hdReady || hdActive || helderActive || netBusy) return;
  if (xTaskGetCurrentTaskHandle() != hdLoopTask) return;
  touch_poll();                                                // houdt lang aanraken bij, ook als niemand een knop vraagt
  if (touchStopReq) {                                          // gebaar "Timer stoppen"
    touchStopReq = false;
    if (timer_busy()) { touchStopShow = timerOn; request_timer(0); }
  }
  if (touchCalReq) { touchCalReq = false; touchLongReq = false; tc_run(); return; }
  if (touchLongReq) { touchLongReq = false; hd_run(); return; }
  static bool bootWas = true;                                  // al ingedrukt bij het opstarten: eerst los
  bool boot = boot_button_pressed();
  bool press = boot && !bootWas;
  bootWas = boot;
  if (press && !touchDirect && !timer_busy()) helder_run();
}

#endif
