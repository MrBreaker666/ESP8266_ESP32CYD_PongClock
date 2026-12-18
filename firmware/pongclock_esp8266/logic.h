// Rekenlogica zonder hardware (ook op de computer te testen): tekst voor het scherm, slaaptijden, datums.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define MSG_MAX       144     // langste melding (tekens na omzetten)
#define MSG_BIG_W       8     // grote letters: 8 per regel, 2 regels
#define MSG_TINY_W     12     // kleine letters: 12 per regel, 3 regels per pagina
#define MSG_MAX_LINES  28
#define MSG_BOX_BIG_W   7     // binnen de rand: 1 regel van 7 grote letters,
#define MSG_BOX_TINY_W 11     // of 2 regels van 11 kleine letters
// speciale dagen "Tonen": dezelfde keuzes op de webpagina en in Home Assistant
#define EVERY_CHOICES  6
static const uint8_t EVERY_MIN[EVERY_CHOICES] = { 0, 5, 10, 15, 30, 60 };
static const char *const EVERY_NAMES[EVERY_CHOICES] =
  { "niet", "elke 5 minuten", "elke 10 minuten", "elk kwartier", "elk half uur", "elk uur" };

// Pac-Man-modus: een figuurtje (Pac-Man of spookje) dat over het scherm loopt
struct MzSprite {
  bool on;
  bool mirror;                  // kijkt naar links
  uint8_t w;
  uint8_t y;                    // bovenste rij
  int x;                        // linker kolom (kan buiten beeld zijn)
  const uint16_t *rows;         // 5 rijen (top: 4 rijen)
  bool top;                     // kopje dat van het plafond naar beneden hangt (rij 0-3); y = zichtbare rijen 0..4
};

// Soort slaapstand in Home Assistant (waarde = ex.sleepDim): 0 scherm uit, 1 gedimd, 2 klok klein
#define SLEEP_KINDS 3
static const char *const SLEEP_KIND_NAMES[SLEEP_KINDS] = { "scherm uit", "gedimd", "klok klein" };


// "Icoontjes bewegen". Opgeslagen waarde (ex.iconStill): 0 en 1 betekenen hetzelfde als t/m v15.7.
#define ICON_MOVE_DAY     0                // buiten de slaapperiode (standaard)
#define ICON_MOVE_NEVER   1
#define ICON_MOVE_ALWAYS  2
#define ICON_MOVE_CHOICES 3
static const char *const ICON_MOVE_NAMES[ICON_MOVE_CHOICES] = { "buiten de slaapperiode", "nooit", "altijd" };
static const uint8_t ICON_MOVE_ORDER[ICON_MOVE_CHOICES] =       // volgorde in de keuzelijsten
  { ICON_MOVE_NEVER, ICON_MOVE_DAY, ICON_MOVE_ALWAYS };

#define NAME_MAX       24     // naam van de klok (bytes)

// een stroom van de Matrix-regen (hier gedeclareerd vanwege de Arduino-prototypes)
struct MatrixDrop {
  int8_t  head;                 // y van het voorste punt (negatief: nog boven het scherm)
  uint8_t len, speed;           // lengte van de staart, en 1 stap per 'speed' beelden
};

struct MsgLayout {
  bool    big;                                   // true: grote letters
  uint8_t lines;                                 // aantal regels
  uint8_t pages;                                 // aantal pagina's
  uint8_t perPage;                               // regels per pagina
  bool    boxed;                                 // ruimte vrijhouden voor de rand
  char    line[MSG_MAX_LINES][MSG_TINY_W + 1];
};

// ---- icoontjes ----
// In de schermtekst is een icoontje twee bytes: de code (1..ICON_COUNT) en ICON_FILL.
// Zo telt het bij het verdelen over regels als twee letters. Tekeningen: icons.h (zelfde volgorde).
#define ICON_COUNT 20
#define ICON_FILL  0x1F
static const char *const ICON_NAMES[ICON_COUNT] = {
  "bel", "hart", "mail", "smiley", "sip", "huis", "telefoon", "letop", "vink", "kruis",
  "ster", "muziek", "koffie", "cadeau", "zon", "regen", "auto", "was", "vuilnis", "eten" };
struct IconAlias { const char *name; uint8_t icon; };
static const IconAlias ICON_ALIASES[] = {        // andere namen voor {..}
  {"envelop",3}, {"post",3}, {"blij",4}, {"verdrietig",5}, {"thuis",6}, {"tel",7},
  {"waarschuwing",8}, {"ok",9}, {"fout",10}, {"taart",14}, {"wolk",16}, {"afval",19} };
// emoji en andere tekens (Unicode) die een icoontje worden
struct IconCode { uint32_t cp; uint8_t icon; };
static const IconCode ICON_CODES[] = {
  {0x1F514,1}, {0x1F6CE,1},
  {0x2764,2}, {0x2665,2}, {0x1F495,2}, {0x1F496,2}, {0x1F499,2}, {0x1F49A,2}, {0x1F49B,2}, {0x1F60D,2},
  {0x2709,3}, {0x1F4E7,3}, {0x1F4E8,3}, {0x1F4E9,3}, {0x1F4EC,3}, {0x1F4EB,3},
  {0x263A,4}, {0x1F600,4}, {0x1F601,4}, {0x1F603,4}, {0x1F604,4}, {0x1F60A,4}, {0x1F642,4},
  {0x2639,5}, {0x1F622,5}, {0x1F62D,5}, {0x1F641,5}, {0x1F61E,5},
  {0x1F3E0,6}, {0x1F3E1,6},
  {0x260E,7}, {0x1F4DE,7}, {0x1F4F1,7},
  {0x26A0,8},
  {0x2705,9}, {0x2714,9}, {0x2713,9},
  {0x274C,10}, {0x2716,10}, {0x2717,10},
  {0x2B50,11}, {0x2605,11}, {0x1F31F,11},
  {0x266A,12}, {0x266B,12}, {0x1F3B5,12}, {0x1F3B6,12},
  {0x2615,13},
  {0x1F381,14}, {0x1F382,14},
  {0x2600,15}, {0x1F31E,15},
  {0x2601,16}, {0x1F327,16}, {0x2614,16},
  {0x1F697,17}, {0x1F698,17},
  {0x1F9FA,18}, {0x1F455,18},
  {0x1F5D1,19},
  {0x1F374,20}, {0x1F37D,20} };

static bool is_icon(char c) { return (uint8_t)c >= 1 && (uint8_t)c <= ICON_COUNT; }

// breedte op het scherm van een teken, inclusief 1 punt tussenruimte
static uint8_t char_advance(char c, bool big) {
  if (is_icon(c)) return big ? 8 : 6;
  if ((uint8_t)c == ICON_FILL) return 0;
  return big ? 6 : 4;
}

static int line_width(const char *s, bool big) {
  int w = 0;
  for (; *s; s++) w += char_advance(*s, big);
  return w ? w - 1 : 0;
}

// naam tussen accolades -> icoonnummer, 0 = onbekend. Hoofdletters en spaties maken niet uit.
static uint8_t icon_by_name(const char *s, size_t len) {
  char n[16];
  size_t k = 0;
  for (size_t i = 0; i < len; i++) {
    char c = s[i];
    if (c == ' ') continue;
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (k + 1 >= sizeof(n)) return 0;
    n[k++] = c;
  }
  n[k] = 0;
  for (int i = 0; i < ICON_COUNT; i++) if (!strcmp(n, ICON_NAMES[i])) return i + 1;
  for (const IconAlias &a : ICON_ALIASES) if (!strcmp(n, a.name)) return a.icon;
  return 0;
}

static bool tiny_has(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
         (c && strchr(" .'!?+-:,/%", c));
}
static bool big_has(char c) {
  return is_icon(c) || (uint8_t)c == ICON_FILL || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || (c && strchr(" .':", c));
}

// Zet UTF-8 tekst om naar tekens die het scherm kent: accenten vervallen (é -> e), onbekend wordt spatie.
// {naam} en bekende emoji worden een icoontje.
static void text_sanitize(const char *in, size_t inLen, char *out, size_t outSize) {
  // Latin-1 aanvulling: UTF-8 0xC3 0x80..0xBF
  static const char *const latin[64] = {
    "A","A","A","A","A","A","AE","C","E","E","E","E","I","I","I","I",
    "D","N","O","O","O","O","O","x","O","U","U","U","U","Y","","ss",
    "a","a","a","a","a","a","ae","c","e","e","e","e","i","i","i","i",
    "d","n","o","o","o","o","o","/","o","u","u","u","u","y","","y" };
  size_t n = 0, i = 0;
  if (!outSize) return;
  while (i < inLen && in[i]) {
    uint8_t c = (uint8_t)in[i];
    const char *rep = nullptr;
    char one[2] = { 0, 0 };
    uint8_t icon = 0;
    if (c == '{') {                              // {bel}, {hart}, ...
      size_t e = i + 1;
      while (e < inLen && e - i <= 16 && in[e] && in[e] != '}' && in[e] != '{') e++;
      if (e < inLen && in[e] == '}') icon = icon_by_name(in + i + 1, e - i - 1);
      if (icon) i = e + 1;
    } else if (c == 7) {                         // ASCII BEL
      icon = 1; i++;
    } else if (c >= 0xE0) {                      // emoji: Unicode-nummer opzoeken
      size_t len = (c >= 0xF0) ? 4 : 3;
      uint32_t cp = c & (len == 4 ? 0x07 : 0x0F);
      size_t k = 1;
      while (k < len && i + k < inLen && ((uint8_t)in[i + k] & 0xC0) == 0x80) cp = (cp << 6) | ((uint8_t)in[i + k++] & 0x3F);
      if (k == len) {
        // onzichtbare toevoegingen bij emoji (variatie, verbinding, huidskleur) overslaan
        if (cp == 0xFE0E || cp == 0xFE0F || cp == 0x200D || (cp >= 0x1F3FB && cp <= 0x1F3FF)) { i += len; continue; }
        for (const IconCode &m : ICON_CODES) if (m.cp == cp) icon = m.icon;
        if (icon) i += len;
      }
    }
    if (icon) {
      if (n + 2 < outSize) { out[n++] = (char)icon; out[n++] = ICON_FILL; }
      continue;
    }
    if (c < 0x80) {
      i++;
      if (c == '"' || c == '`') one[0] = '\'';
      else if (c == ';') one[0] = ',';
      else if (c == '_' || c == '=') one[0] = '-';
      else if (c == '&') one[0] = '+';
      else one[0] = tiny_has((char)c) ? (char)c : ' ';
      rep = one;
    } else {
      size_t len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
      uint8_t c1 = (i + 1 < inLen) ? (uint8_t)in[i + 1] : 0;
      uint8_t c2 = (i + 2 < inLen) ? (uint8_t)in[i + 2] : 0;
      if (c == 0xC3 && c1 >= 0x80 && c1 <= 0xBF) rep = latin[c1 - 0x80];
      else if (c == 0xE2 && c1 == 0x80 && c2 >= 0x98 && c2 <= 0x9F) rep = "'";
      else if (c == 0xE2 && c1 == 0x80 && c2 >= 0x90 && c2 <= 0x95) rep = "-";
      else if (c == 0xE2 && c1 == 0x80 && c2 == 0xA6) rep = "...";
      else if (c == 0xE2 && c1 == 0x82 && c2 == 0xAC) rep = "EUR";
      else if (c == 0xC2 && c1 == 0xB0) rep = "";          // gradenteken: weglaten
      else rep = " ";
      for (size_t k = 0; k < len && i < inLen && in[i]; k++) {   // niet voorbij einde of volgend teken
        if (k && ((uint8_t)in[i] & 0xC0) != 0x80) break;
        i++;
      }
    }
    for (; *rep; rep++) {
      if (*rep == ' ' && (n == 0 || out[n - 1] == ' ')) continue;   // dubbele spaties samenvoegen
      if (n + 1 < outSize) out[n++] = *rep;
    }
  }
  while (n && out[n - 1] == ' ') n--;
  out[n] = 0;
}

// Woorden over regels van 'width' tekens verdelen; te lange woorden worden geknipt.
static uint8_t text_wrap(const char *text, uint8_t width, char lines[][MSG_TINY_W + 1], uint8_t maxLines, bool *cut) {
  uint8_t n = 0, used = 0;
  if (cut) *cut = false;
  lines[0][0] = 0;
  const char *p = text;
  while (*p) {
    while (*p == ' ') p++;
    if (!*p) break;
    size_t len = strcspn(p, " ");
    if (used && used + 1 + len > width) {
      if (n + 1 >= maxLines) { if (cut) *cut = true; break; }
      lines[++n][0] = 0; used = 0;
    }
    if (used) { lines[n][used++] = ' '; lines[n][used] = 0; }
    while (len) {
      size_t take = len < (size_t)(width - used) ? len : (size_t)(width - used);
      if (take && take < len && is_icon(p[take - 1])) take--;   // een icoontje niet doormidden knippen
      memcpy(lines[n] + used, p, take);
      used += take; lines[n][used] = 0;
      p += take; len -= take;
      if (len) {
        if (cut) *cut = true;                      // woord moest geknipt worden
        if (n + 1 >= maxLines) return n + 1;
        lines[++n][0] = 0; used = 0;
      }
    }
  }
  return used || n ? n + 1 : 0;
}

// Past de tekst in grote letters (2 regels, binnen de rand 1), dan groot;
// anders kleine letters in pagina's van 3 regels (binnen de rand 2).
static void message_layout(const char *text, MsgLayout &m, bool boxed = false) {
  m.boxed = boxed;
  bool bigOk = true;
  for (const char *p = text; *p; p++) if (!big_has(*p)) bigOk = false;
  bool cut = false;
  if (bigOk) {
    uint8_t max = boxed ? 1 : 2;
    uint8_t n = text_wrap(text, boxed ? MSG_BOX_BIG_W : MSG_BIG_W, m.line, max, &cut);
    if (!cut) { m.big = true; m.lines = n; m.pages = 1; m.perPage = max; return; }
  }
  m.big = false;
  m.perPage = boxed ? 2 : 3;
  m.lines = text_wrap(text, boxed ? MSG_BOX_TINY_W : MSG_TINY_W, m.line, MSG_MAX_LINES, nullptr);
  m.pages = m.lines ? (m.lines + m.perPage - 1) / m.perPage : 1;
}

// Naam van de klok: zonder stuurtekens, aanhalingstekens en backslash (gaat in JSON), spaties aan de randen weg.
static void name_clean(const char *in, char *out, size_t outSize) {
  size_t n = 0;
  while (*in) {
    uint8_t c = (uint8_t)*in;
    size_t len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
    bool ok = c >= 32 && c != 127 && c != '"' && c != '\\' && !(c >= 0x80 && c < 0xC0) && c < 0xF8;
    for (size_t k = 1; ok && k < len; k++) if (((uint8_t)in[k] & 0xC0) != 0x80) ok = false;
    if (!ok) { in++; continue; }
    if (n + len >= outSize) break;
    if (!(c == ' ' && n == 0)) { memcpy(out + n, in, len); n += len; }
    in += len;
  }
  while (n && out[n - 1] == ' ') n--;
  out[n] = 0;
}

// Netwerknaam: "Keuken" -> "pongklok-keuken"; "Pong Klok" of leeg -> "pongklok". Maximaal 32 tekens.
static void host_slug(const char *name, char *out, size_t outSize) {
  char plain[64], slug[64];
  text_sanitize(name, strlen(name), plain, sizeof(plain));
  size_t n = 0;
  for (const char *p = plain; *p && n + 1 < sizeof(slug); p++) {
    char c = *p;
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) slug[n++] = c;
    else if (n && slug[n - 1] != '-') slug[n++] = '-';
  }
  while (n && slug[n - 1] == '-') n--;
  slug[n] = 0;
  const char *rest = slug;
  if (!strncmp(rest, "pong-klok", 9)) rest += 9;
  else if (!strncmp(rest, "pongklok", 8)) rest += 8;
#if defined(ESP32)
  else if (!strncmp(rest, "pong-cyd", 8)) rest += 8;      // CYD: "Pong CYD" -> pongcyd.local
  else if (!strncmp(rest, "pongcyd", 7)) rest += 7;
  else if (!strncmp(rest, "pong-t-deck", 11)) rest += 11;   // T-Deck: "Pong T-Deck" -> pongtdeck.local
#endif
  while (*rest == '-') rest++;
  if (outSize > 33) outSize = 33;
  snprintf(out, outSize, NET_HOSTNAME "%s%s", *rest ? "-" : "", rest);
  size_t l = strlen(out);
  while (l && out[l - 1] == '-') out[--l] = 0;
}

// Tijdzones voor de keuzelijst: de tabel staat in zones.h (in flash).
#include "zones.h"
#define TZ_SHORT_COUNT 19
// de keuzes die ook in de portal staan (daar is te weinig geheugen voor de hele lijst)
static const uint8_t TZ_SHORT[TZ_SHORT_COUNT] = { 3, 5, 10, 14, 18, 24, 32, 39, 50, 53, 58, 77, 81, 94, 101, 107, 115, 122, 134 };

static TimeZoneChoice tz_get(int zone) {
  TimeZoneChoice z;
  memcpy_P(&z, &TIME_ZONES[zone], sizeof(z));
  return z;
}

// Welke keuze hoort bij deze tekst? -1 = eigen instelling. 'autoDst' = vinkje zomer-/wintertijd.
static int tz_find(const char *tz, bool *autoDst) {
  *autoDst = true;
  for (int i = 0; i < TIME_ZONE_COUNT; i++) {
    TimeZoneChoice z = tz_get(i);
    if (z.dst[0] && !strcmp(tz, z.dst)) return i;
    if (!strcmp(tz, z.std)) { *autoDst = !z.dst[0]; return i; }
  }
  return -1;
}

static void tz_string(int zone, bool autoDst, char *out, size_t outSize) {
  TimeZoneChoice z = tz_get(zone);
  snprintf(out, outSize, "%s", (autoDst && z.dst[0]) ? z.dst : z.std);
}

// Valt 'now' (minuten na middernacht) in de periode start..end? Mag over middernacht heen lopen.
static bool in_window(int now, int start, int end) {
  if (start == end) return false;
  if (start < end) return now >= start && now < end;
  return now >= start || now < end;
}

static bool date_valid(int day, int month) {
  static const uint8_t len[12] = { 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  return month >= 1 && month <= 12 && day >= 1 && day <= len[month - 1];
}

// "HH:MM" -> minuten na middernacht, -1 bij ongeldige invoer
static int parse_hhmm(const char *s) {
  int h, m; char extra;
  if (!s || sscanf(s, "%d:%d%c", &h, &m, &extra) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return -1;
  return h * 60 + m;
}

// geheel getal binnen grenzen, anders fallback
static long parse_int(const char *s, long lo, long hi, long fallback) {
  if (!s || !*s) return fallback;
  long v = 0; const char *p = s;
  for (; *p >= '0' && *p <= '9'; p++) { v = v * 10 + (*p - '0'); if (v > 1000000L) return fallback; }
  if (p == s) return fallback;
  if (*p == '.') { p++; while (*p == '0') p++; }       // Home Assistant kan "12.0" sturen
  if (*p || v < lo || v > hi) return fallback;
  return v;
}

// MQTT-modus: weergave van de waarden
static const char *const KV_STYLE_NAMES[2] = { "Klein", "Scrollend" };

// Snake-modus: toestand van de slang (kop = index 0; maximaal 40 lang)
struct SnakeState {
  uint8_t len;
  uint8_t dir;
  uint8_t apple;                    // 1 = er ligt een appeltje
  uint8_t ax, ay;                   // het appeltje
  uint8_t x[41];            // kop = index 0
  uint8_t y[41];
};
