// Weer-modus: links een bewegend weericoontje (14x14), rechts bovenin de klok in het kleine
// lettertype en daaronder de temperatuur in het grote lettertype.
// Bron (instelbaar op de webpagina en in Home Assistant):
//  0 = Home Assistant/MQTT: de klok luistert op een topic voor de temperatuur en een topic voor de
//      weertoestand (bijv. via mqtt_statestream: weather.thuis => rainy, sunny, cloudy ...).
//  1 = internet: de klok vraagt elke 15 minuten het weer op bij wttr.in (gewone HTTP, kleine
//      reactie), voor de plaats die op de webpagina staat.
// Het icoontje beweegt alleen als de icoontjes mogen bewegen; de tijd klopt altijd.

#define WX_FRAME_MS     400
#define WX_STALE_MS     (3UL * 3600UL * 1000UL)      // zonder vers bericht verdwijnt het weer na 3 uur
#define WX_FETCH_MS     (15UL * 60UL * 1000UL)
#define WX_RETRY_MS     (2UL * 60UL * 1000UL)

enum { WC_NONE = 0, WC_SUN, WC_NIGHT, WC_CLOUD, WC_PART, WC_PARTN, WC_RAIN, WC_POUR, WC_SNOW, WC_STORM, WC_FOG };

static float wxTemp;
static bool wxTempOk = false;
static byte wxCond = WC_NONE;
static unsigned long wxTempAt, wxCondAt;
static unsigned long wxFetchAt = 0;
static bool wxFetched = false;               // er is minstens een keer iets opgehaald

// is het nu (ongeveer) nacht? Zomer: 22-06 uur, winter: 17-08 uur
static bool wx_night() {
  bool summer = rtc[5] >= 4 && rtc[5] <= 9;
  return summer ? (rtc[2] < 6 || rtc[2] >= 22) : (rtc[2] < 8 || rtc[2] >= 17);
}

static char *wx_lower(char *s) { for (char *p = s; *p; p++) *p = tolower((unsigned char)*p); return s; }

// zoekt in tekst (al in kleine letters) naar woorden en geeft de weersoort terug
static byte wx_cond_from_text(const char *t) {
  bool night = wx_night();
  if (strstr(t, "thunder") || strstr(t, "lightning") || strstr(t, "storm")) return WC_STORM;
  if (strstr(t, "snow") || strstr(t, "sleet") || strstr(t, "blizzard") || strstr(t, "hail") || strstr(t, "ice")) return WC_SNOW;
  if (strstr(t, "pouring") || strstr(t, "heavy rain") || strstr(t, "torrential")) return WC_POUR;
  if (strstr(t, "rain") || strstr(t, "drizzle") || strstr(t, "shower")) return WC_RAIN;
  if (strstr(t, "fog") || strstr(t, "mist") || strstr(t, "haze") || strstr(t, "exceptional")) return WC_FOG;
  if (strstr(t, "partly") || strstr(t, "partial")) return night ? WC_PARTN : WC_PART;
  if (strstr(t, "cloud") || strstr(t, "overcast") || strstr(t, "windy")) return WC_CLOUD;
  if (strstr(t, "clear-night")) return WC_NIGHT;
  if (strstr(t, "sunny") || strstr(t, "clear")) return night ? WC_NIGHT : WC_SUN;
  return WC_NONE;
}

// haalt het getal (eventueel uit JSON met de sleutel 'key') uit een bericht
static bool wx_number(const char *payload, const char *key, float *out) {
  const char *p = payload;
  if (key[0]) {
    char pat[20];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(payload, pat);
    if (!p) return false;
    p += strlen(pat);
    while (*p == ' ') p++;
    if (*p != ':') return false;
    p++;
  }
  while (*p == ' ' || *p == '"' || *p == '+') p++;
  char *end = NULL;
  double x = strtod(p, &end);
  if (end == p || x < -80 || x > 80) return false;
  *out = (float)x;
  return true;
}

// uit de MQTT-callback
void wx_incoming_temp(const char *payload) {
  float x;
  if (wx_number(payload, wx.tempKey, &x)) { wxTemp = x; wxTempOk = true; wxTempAt = millis(); }
}

void wx_incoming_cond(const char *payload) {
  char t[40];
  byte n = 0;
  for (const char *p = payload; *p && n < sizeof(t) - 1; p++) if (*p != '"' && *p != ' ') t[n++] = *p;
  t[n] = 0;
  wx_lower(t);
  byte c = wx_cond_from_text(t);
  if (c != WC_NONE) { wxCond = c; wxCondAt = millis(); }
}

// internet: "+8°C|Light rain" van wttr.in. wxStatus vertelt op de webpagina wat er mis ging.
static char wxStatus[64] = "nog niet opgehaald";
const char *wx_status() { return wxStatus; }

static bool wx_fetch() {
  wxFetched = false;                                                    // pas weer true na een geslaagde poging
  if (WiFi.status() != WL_CONNECTED) { strcpy(wxStatus, "geen WiFi"); return false; }
  if (ESP.getFreeHeap() < 12000) { strcpy(wxStatus, "te weinig geheugen"); return false; }
  WiFiClient c;
#if BOARD_CYD
  c.setTimeout(5);                                                      // ESP32 (core 2.x): in seconden
#else
  c.setTimeout(5000);
#endif
  if (!c.connect("wttr.in", 80)) { strcpy(wxStatus, "geen verbinding met wttr.in"); return false; }
  char place[80];
  byte n = 0;
  for (const char *p = wx.place; *p && n < sizeof(place) - 4; p++) {
    if (isalnum((unsigned char)*p) || *p == ',' || *p == '.' || *p == '-') place[n++] = *p;
    else if (*p == ' ') place[n++] = '+';
  }
  place[n] = 0;
  c.printf("GET /%s?format=%%t%%7C%%C&m HTTP/1.0\r\nHost: wttr.in\r\nUser-Agent: curl/8.0\r\nAccept: */*\r\nConnection: close\r\n\r\n", place);

  // statusregel, dan de kopregels overslaan (die zijn langer dan wat de body nodig heeft), dan de body
  char line[96], body[96];
  byte ll = 0, bl = 0;
  int stage = 0, status = 0, blank = 0;                                 // 0 = statusregel, 1 = kopregels, 2 = body
  unsigned long t0 = millis();
  while ((c.connected() || c.available()) && millis() - t0 < 8000 && bl < sizeof(body) - 1) {
    if (!c.available()) { delay(5); yield(); continue; }
    char ch = c.read();
    if (stage < 2) {
      if (ch == '\r') continue;
      if (ch == '\n') {
        line[ll] = 0;
        if (stage == 0) { status = (!strncmp(line, "HTTP/1.", 7) && ll > 9) ? atoi(line + 9) : 0; stage = 1; }
        else if (ll == 0) stage = 2;
        ll = 0;
      } else if (ll < sizeof(line) - 1) line[ll++] = ch;
    } else body[bl++] = ch;
  }
  c.stop();
  body[bl] = 0;
  if (status == 0) { snprintf(wxStatus, sizeof(wxStatus), "geen antwoord (%lu s)", (millis() - t0) / 1000); return false; }
  if (status != 200) { snprintf(wxStatus, sizeof(wxStatus), "wttr.in antwoordde HTTP %d", status); return false; }
  const char *bar = strchr(body, '|');
  float x;
  if (!bar || !wx_number(body, "", &x)) {
    for (char *q = body; *q; q++) if (*q == '\r' || *q == '\n') *q = ' ';
    body[28] = 0;
    snprintf(wxStatus, sizeof(wxStatus), "onbekend antwoord: %s", body);
    return false;
  }
  char t[60];
  strlcpy(t, bar + 1, sizeof(t));
  for (char *q = t; *q; q++) if (*q == '\r' || *q == '\n') *q = 0;
  wx_lower(t);
  wxTemp = x; wxTempOk = true; wxTempAt = millis();
  wxCond = wx_cond_from_text(t); wxCondAt = millis();
  wxFetched = true;
  snprintf(wxStatus, sizeof(wxStatus), "ok: %s", t);
  return true;
}

void wx_refresh() { wxFetchAt = 0; wxTempOk = false; wxCond = WC_NONE; }

void apply_wx_source(byte s) {
  if (s > 1 || s == wx.source) return;
  wx.source = s;
  wxFetchAt = 0;
  wxTempOk = false; wxCond = WC_NONE;
  settings_save();
  mqtt_wx_subscribe();
}

// ---- het icoontje: 14 kolommen, bit y = rij ----
static void wx_px(uint16_t *icon, int x, int y) {
  if (x >= 0 && x < 14 && y >= 0 && y < 14) icon[x] |= 1 << y;
}
static void wx_disc(uint16_t *icon, int cx, int cy, int r2) {          // schijf met straal^2 = r2
  for (int y = -4; y <= 4; y++)
    for (int x = -4; x <= 4; x++)
      if (x * x + y * y <= r2) wx_px(icon, cx + x, cy + y);
}
static void wx_cloud(uint16_t *icon, int oy) {                          // wolk van 14 x 7
  for (int y = 0; y < 7; y++)
    for (int x = 0; x < 14; x++) {
      int a = (x - 4) * (x - 4) + (y - 4) * (y - 4), b = (x - 8) * (x - 8) + (y - 3) * (y - 3), d = (x - 11) * (x - 11) + (y - 4) * (y - 4);
      bool on = a <= 10 || b <= 10 || d <= 5 || (x >= 2 && x <= 12 && y >= 4);
      if (on) wx_px(icon, x, oy + y);
    }
}
static void wx_sun(uint16_t *icon, int cx, int cy, int r2, int ray, byte frame) {
  wx_disc(icon, cx, cy, r2);
  int a = ray, b = ray + 1;
  if (frame & 1) {                                                      // diagonale stralen
    int e = (ray * 7 + 5) / 10;
    wx_px(icon, cx - e - 1, cy - e - 1); wx_px(icon, cx + e + 1, cy - e - 1);
    wx_px(icon, cx - e - 1, cy + e + 1); wx_px(icon, cx + e + 1, cy + e + 1);
  } else {
    for (int k = a; k <= b; k++) { wx_px(icon, cx, cy - k); wx_px(icon, cx, cy + k); wx_px(icon, cx - k, cy); wx_px(icon, cx + k, cy); }
  }
}
static void wx_moon(uint16_t *icon, int cx, int cy, int r2, int cut2) {
  for (int y = -4; y <= 4; y++)
    for (int x = -4; x <= 4; x++) {
      if (x * x + y * y > r2) continue;
      int bx = x - 2, by = y + 1;
      if (bx * bx + by * by <= cut2) continue;
      wx_px(icon, cx + x, cy + y);
    }
}
static void wx_icon(uint16_t *icon, byte cond, byte f) {
  memset(icon, 0, 14 * sizeof(uint16_t));
  f &= 3;
  switch (cond) {
    case WC_SUN: wx_sun(icon, 6, 6, 9, 5, f); break;
    case WC_NIGHT:
      wx_moon(icon, 6, 6, 16, 8);
      if (f < 2) { wx_px(icon, 11, 2); wx_px(icon, 10, 2); wx_px(icon, 11, 1); wx_px(icon, 11, 3); }
      else wx_px(icon, 11, 2);
      break;
    case WC_PART: wx_sun(icon, 4, 4, 5, 3, f); wx_cloud(icon, 6 + (f == 2)); break;
    case WC_PARTN: wx_moon(icon, 4, 4, 9, 4); wx_cloud(icon, 6 + (f == 2)); break;
    case WC_CLOUD: wx_cloud(icon, 4 + (f == 1 || f == 2)); break;
    case WC_RAIN: case WC_POUR: case WC_SNOW: case WC_STORM: {
      wx_cloud(icon, 0);
      if (cond == WC_RAIN) {
        for (int i = 0; i < 4; i++) { int y = 8 + (f + i) % 4; wx_px(icon, 2 + i * 3, y); wx_px(icon, 2 + i * 3, y + 1); }
      } else if (cond == WC_POUR) {
        for (int i = 0; i < 6; i++) { int y = 8 + (f * 2 + i * 2) % 5; wx_px(icon, 1 + i * 2, y); wx_px(icon, 1 + i * 2, y + 1); }
      } else if (cond == WC_SNOW) {
        for (int i = 0; i < 4; i++) { int y = 8 + (f + i * 2) % 5; wx_px(icon, 2 + i * 3 + ((f + i) & 1), y); }
      } else if (f != 1) {                                              // bliksem flitst
        static const int8_t B[7][2] = { {8,7},{7,8},{6,9},{7,9},{7,10},{6,11},{5,12} };
        for (byte k = 0; k < 7; k++) wx_px(icon, B[k][0], B[k][1]);
        wx_px(icon, 8, 8); wx_px(icon, 8, 10);
      }
      break; }
    case WC_FOG:
      for (int i = 0; i < 4; i++) for (int x = 0; x < 9; x++) wx_px(icon, ((i * 2 + f + x) % 14), 2 + i * 3);
      break;
    default:                                                            // nog geen weer: stippellijn
      for (int x = 1; x < 13; x += 2) wx_px(icon, x, 7);
  }
}

// ---- tekenen ----
static const byte WX_IX = 1, WX_IY = 1;
static uint16_t wxShown[14];
static byte wxTempCols[24];
static byte wxTempN = 0;

static void wx_draw_icon(byte cond, byte f) {
  uint16_t icon[14];
  wx_icon(icon, cond, f);
  for (byte x = 0; x < 14; x++) {
    uint16_t d = icon[x] ^ wxShown[x];
    for (byte y = 0; d; y++, d >>= 1)
      if (d & 1) plot(WX_IX + x, WX_IY + y, (icon[x] >> y) & 1);
    wxShown[x] = icon[x];
  }
}

static void wx_draw_time() {
  byte hours = rtc[2] % 24;
  if (ampm) { if (hours > 12) hours -= 12; if (hours < 1) hours = 12; }
  ht1632_puttinychar(30, 1, (ampm && hours < 10) ? ' ' : '0' + hours / 10);
  ht1632_puttinychar(34, 1, '0' + hours % 10);
  ht1632_puttinychar(41, 1, '0' + rtc[1] / 10);
  ht1632_puttinychar(45, 1, '0' + rtc[1] % 10);
  plot(38, 2, 1);
  plot(38, 4, 1);
}

// temperatuur in het grote lettertype (rij 8..14), rechts uitgelijnd, met een ° erachter
static void wx_draw_temp(bool ok, float t) {
  char s[8];
  if (!ok) strcpy(s, "--");
  else {
    int v = (int)lroundf(t);
    snprintf(s, sizeof(s), "%d`", v);
  }
  byte cols[48];
  int n = 0;
  for (const char *p = s; *p && n + 6 <= 36; p++) {
    for (byte col = 0; col < 5; col++) cols[n++] = kv_bigcol(*p, col);
    cols[n++] = 0;
  }
  n--;                                                                  // geen lege kolom achteraan
  for (byte x = 16; x < 48; x++) {                                      // gebied wissen en opnieuw schrijven
    int c = (int)x - (47 - n + 1);
    byte v = (c >= 0 && c < n) ? cols[c] : 0;
    for (byte row = 0; row < 7; row++) plot(x, 8 + row, (v & (64 >> row)) ? 1 : 0);
  }
}

void weer() {
  cls();
  set_next_date();
  memset(wxShown, 0, sizeof(wxShown));
  if (wx.source == 1) wxFetchAt = 0;                                    // bij het starten meteen ophalen
  byte shownCond = 255, frame = 0;
  int shownMin = -1;
  int shownTemp = -1000;
  bool shownOk = false;
  unsigned long lastFrame = millis();
  bool redraw = true;

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) { redraw = true; }
    unsigned long now = millis();

    if (wx.source == 1 && (wxFetchAt == 0 || now - wxFetchAt >= (wxFetched ? WX_FETCH_MS : WX_RETRY_MS))) {
      wxFetchAt = now ? now : 1;
      wx_fetch();                                                       // kost even tijd; de tijd blijft kloppen
      get_time();
    }

    bool ok = wxTempOk && now - wxTempAt < WX_STALE_MS;
    byte cond = (wxCond != WC_NONE && now - wxCondAt < WX_STALE_MS) ? wxCond : WC_NONE;
    if (cond != WC_NONE) {
      // dag/nacht kan veranderen zonder nieuw bericht: zon <-> maan en half bewolkt
      if (cond == WC_SUN && wx_night()) cond = WC_NIGHT;
      else if (cond == WC_NIGHT && !wx_night()) cond = WC_SUN;
      else if (cond == WC_PART && wx_night()) cond = WC_PARTN;
      else if (cond == WC_PARTN && !wx_night()) cond = WC_PART;
    }
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_quiet()));

    if (redraw) {
      redraw = false;
      cls();
      memset(wxShown, 0, sizeof(wxShown));
      shownCond = 255; shownMin = -1; shownTemp = -1000; shownOk = !ok;
    }
    if (shownMin != rtc[1]) {
      shownMin = rtc[1];
      for (byte x = 29; x < 48; x++) for (byte y = 0; y < 7; y++) plot(x, y, 0);
      wx_draw_time();
    }
    int tNow = ok ? (int)lroundf(wxTemp) : -999;
    if (tNow != shownTemp || ok != shownOk) { shownTemp = tNow; shownOk = ok; wx_draw_temp(ok, wxTemp); }
    if (moves && now - lastFrame >= WX_FRAME_MS) { lastFrame = now; frame++; shownCond = 254; }
    if (cond != shownCond) { shownCond = cond; wx_draw_icon(cond, moves ? frame : 0); }
    delay(5);
  }
}
