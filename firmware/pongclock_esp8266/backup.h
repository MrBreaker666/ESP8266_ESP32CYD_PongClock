// Back-up van de instellingen als leesbaar tekstbestand (regels "sleutel=waarde").
// Wachtwoorden staan er bewust niet in.
#pragma once
#include "settings.h"

#define BACKUP_HEADER  "PONGKLOK-INSTELLINGEN 1"
#define BACKUP_MAX     4096          // grootste bestand dat wordt teruggezet

// Zet een tekstveld alleen als het past.
static bool backup_str(char *dst, size_t size, const char *v) {
  if (strlen(v) >= size) return false;
  memset(dst, 0, size);
  strcpy(dst, v);
  return true;
}

static bool backup_num(const char *v, long lo, long hi, long &out) {
  out = parse_int(v, lo, hi, -1);
  return out >= 0;
}

// Leest een back-up in 'c', 'x' en 'n' (kopieën van de huidige instellingen; onbekende sleutels
// worden overgeslagen, ontbrekende blijven staan). 0 = goed, anders het nummer van de foute regel,
// -1 = geen back-up van de klok, -2 = bestand niet compleet.
static int backup_read(const char *text, int maxMode, Settings &c, Extra &x, NameBlock &n, Event *days) {
  char line[160];
  int nr = 0, dayCount = 0, dayExpected = -1;
  bool header = false, complete = false;
  if ((uint8_t)text[0] == 0xEF && (uint8_t)text[1] == 0xBB && (uint8_t)text[2] == 0xBF) text += 3;   // Kladblok-BOM

  while (*text) {
    size_t len = strcspn(text, "\n");
    nr++;
    size_t used = len;
    while (used && (text[used - 1] == '\r' || text[used - 1] == ' ')) used--;
    if (used >= sizeof(line)) return nr;
    memcpy(line, text, used);
    line[used] = 0;
    text += len;
    if (*text) text++;
    if (!line[0] || line[0] == '#') continue;
    if (!header) {
      if (strcmp(line, BACKUP_HEADER)) return -1;
      header = true;
      continue;
    }
    if (!strcmp(line, "einde")) { complete = true; break; }
    char *v = strchr(line, '=');
    if (!v) return nr;
    *v++ = 0;
    const char *k = line;
    long z;
    bool ok = true;
    if      (!strcmp(k, "naam"))         { name_clean(v, n.name, NAME_MAX + 1); if (!strcmp(n.name, DEFAULT_NAME)) n.name[0] = 0; }
    else if (!strcmp(k, "modus"))        { if ((ok = backup_num(v, 0, maxMode, z))) c.mode = z; }
    else if (!strcmp(k, "klok12"))       { if ((ok = backup_num(v, 0, 1, z))) c.ampm = z; }
    else if (!strcmp(k, "helderheid"))   { if ((ok = backup_num(v, 0, 15, z))) c.brightness = z; }
    else if (!strcmp(k, "random"))       { if ((ok = backup_num(v, 0, 1, z))) c.randomOn = z; }
    else if (!strcmp(k, "tijdzone"))     ok = v[0] && backup_str(c.tz, sizeof(c.tz), v);
    else if (!strcmp(k, "ntp"))          ok = v[0] && backup_str(c.ntp, sizeof(c.ntp), v);
    else if (!strcmp(k, "slaap"))        { if ((ok = backup_num(v, 0, 1, z))) x.sleepOn = z; }
    else if (!strcmp(k, "slaapsoort"))   { if ((ok = backup_num(v, 0, 2, z))) x.sleepDim = z; }
    else if (!strcmp(k, "dimhelderheid")){ if ((ok = backup_num(v, 0, 15, z))) x.dimLevel = z; }
    else if (!strcmp(k, "slaapmeld"))    { if ((ok = backup_num(v, 0, 1, z))) x.sleepNotify = z; }
    else if (!strcmp(k, "slaapvan"))     { z = parse_hhmm(v); if ((ok = z >= 0)) x.sleepStart = z; }
    else if (!strcmp(k, "slaaptot"))     { z = parse_hhmm(v); if ((ok = z >= 0)) x.sleepEnd = z; }
    else if (!strcmp(k, "meldingstijl")) { if ((ok = backup_num(v, 0, NOTIFY_STYLES - 1, z))) x.notifyStyle = z; }
    else if (!strcmp(k, "pongknipper"))  { if ((ok = backup_num(v, 0, 1, z))) x.pongBlink = z; }
    else if (!strcmp(k, "autodatum"))    { if ((ok = backup_num(v, 0, 1, z))) x.autoDate = z; }
    else if (!strcmp(k, "nieuwjaar"))    { if ((ok = backup_num(v, 0, 1, z))) x.nyOff = !z; }
    else if (!strcmp(k, "randomminuten")){ if ((ok = backup_num(v, 1, 1440, z))) x.randomMins = z; }
    else if (!strcmp(k, "randommasker")) { if ((ok = backup_num(v, 0, 0x1FFFF, z))) { uint32_t mm = z ? (uint32_t)z : RANDOM_MASK_DEFAULT; x.randomMask = (uint16_t)(mm & 0xFFFF); x.randomHi = (uint8_t)((mm >> 16) & 1); } }
    else if (!strcmp(k, "iconenbewegen")) { if ((ok = backup_num(v, 0, 2, z)))
                                            x.iconStill = z == 0 ? ICON_MOVE_NEVER : z == 1 ? ICON_MOVE_DAY : ICON_MOVE_ALWAYS; }
    else if (!strcmp(k, "mqtthost"))     ok = backup_str(x.mqttHost, sizeof(x.mqttHost), v);
    else if (!strcmp(k, "mqttpoort"))    { if ((ok = backup_num(v, 1, 65535, z))) x.mqttPort = z; }
    else if (!strcmp(k, "mqttgebruiker")) ok = backup_str(x.mqttUser, sizeof(x.mqttUser), v);
    else if (!strcmp(k, "dagenelke"))    { if ((ok = backup_num(v, 0, 60, z))) x.eventsEvery = z; }
    else if (!strcmp(k, "aantaldagen"))  { if ((ok = backup_num(v, 0, EVENT_COUNT, z))) dayExpected = z; }
    else if (!strcmp(k, "dag")) {
      int d = 0, m = 0, pos = 0;
      ok = dayCount < EVENT_COUNT && sscanf(v, "%d-%d %n", &d, &m, &pos) == 2 && pos > 0 && date_valid(d, m) &&
           v[pos] && backup_str(days[dayCount].text, sizeof(days[dayCount].text), v + pos);
      if (ok) { days[dayCount].day = d; days[dayCount].month = m; dayCount++; }
    }
    if (!ok) return nr;
  }
  if (!header) return -1;
  if (!complete || (dayExpected >= 0 && dayExpected != dayCount) || x.sleepStart == x.sleepEnd) return -2;
  if (dayExpected >= 0) memcpy(x.events, days, EVENT_COUNT * sizeof(Event));
  return 0;
}

static int backup_parse(const char *text, int maxMode, Settings &c, Extra &x, NameBlock &n) {
  Event *days = new Event[EVENT_COUNT]();          // niet op de (kleine) stack
  int result = backup_read(text, maxMode, c, x, n, days);
  delete[] days;
  return result;
}
