// MQTT-modus: de kleine klok rechtsboven, links ervan een label (prefix) en daaronder de waarde die
// Home Assistant (of iets anders) via MQTT instuurt, bijvoorbeeld de buitentemperatuur.
//
//   regel 1: [prefix, max 7 tekens]            [kleine klok]
//   regel 2: [waarde + suffix]                 klein lettertype: 12 tekens, of scrollend in het grote lettertype
//
// Instellen: webpagina > Systeem > Home Assistant (MQTT) > MQTT-modus: waarden. Per waarde (4 stuks)
// een eigen topic waarop de klok luistert; de payload is de waarde en ververst live. Een waarde op een
// eigen topic verouderd niet. Is de payload JSON, geef dan de sleutel op. Het getal wordt afgerond op
// N decimalen. Weergave "Scrollend": tekst langer dan 8 tekens loopt van rechts naar links met
// de ingestelde snelheid (pixels per seconde); kortere tekst staat stil.
// Elke waarde kan aan of uit; alleen de waarden die aan staan komen aan bod. Het wisselinterval (seconden)
// bepaalt hoe lang een waarde blijft staan, in vaste volgorde of (optioneel) willekeurig.
// Daarnaast blijft <voorvoegsel>/waarde1/set .. waarde4/set werken (tekst zonder prefix/suffix; die
// wordt na 30 minuten zonder vernieuwing weer weggehaald).
// De tekst scrolt niet in de slaapperiode (tenzij "Icoontjes bewegen" op "altijd" staat).
// Tekens: letters, cijfers, spatie en . , : - + % / ' ° (andere tekens worden weggelaten).

#define KV_SLOTS         4
#define KV_LEN          33                 // 32 tekens + 0
#define KV_STALE_MS  1800000UL
#define KV_TINY_MAX     12                 // tekens op regel 2 in het kleine lettertype
#define KV_BIG_MAX       8                 // tekens die stilstaand in het grote lettertype passen
#define KV_PRE_MAX       7

static char kvText[KV_SLOTS][KV_LEN];
static unsigned long kvAt[KV_SLOTS];

// Maakt van een binnengekomen tekst iets wat de klok kan tonen: letters, cijfers, spatie en
// . , : - + % / ' en ° (als UTF-8, intern een `). Maximaal 'max' tekens.
static byte kv_clean(char *dst, byte max, const char *src, bool trimEnd) {
  byte n = 0;
  for (const unsigned char *p = (const unsigned char *)src; *p && n < max; p++) {
    char c = 0;
    if (*p == 0xC2 && p[1] == 0xB0) { c = '`'; p++; }
    else if (*p < 0x80 && (isalnum(*p) || strchr(" .,:-+%/'", *p))) c = *p;
    if (c) dst[n++] = c;
  }
  if (trimEnd) while (n && dst[n - 1] == ' ') n--;
  dst[n] = 0;
  return n;
}

// Opslaan van een binnengekomen waarde (komt uit de MQTT-callback): topic <voorvoegsel>/waardeN/set
void mqtt_value_set(byte slot, const char *v) {
  if (slot >= KV_SLOTS) return;
  kv_clean(kvText[slot], KV_LEN - 1, v, true);
  kvAt[slot] = millis();
}

void mqtt_value_clear(byte slot) {
  if (slot < KV_SLOTS) kvText[slot][0] = 0;
}

// Een bericht op het eigen topic van een waarde (instelling op de webpagina): de payload is de
// waarde; hij wordt (eventueel uit JSON) gehaald, afgerond en met het suffix getoond.
void mqtt_value_incoming(byte slot, const char *payload) {
  if (slot >= KV_SLOTS) return;
  const ValSlot &c = vb.s[slot];
  char val[40];
  const char *p = payload;
  byte n = 0;
  if (c.key[0]) {
    char pat[20];
    snprintf(pat, sizeof(pat), "\"%s\"", c.key);
    p = strstr(payload, pat);
    if (!p) return;
    p += strlen(pat);
    while (*p == ' ') p++;
    if (*p != ':') return;
    p++;
  }
  while (*p == ' ') p++;
  if (*p == '"') p++;
  while (*p && *p != '"' && !(c.key[0] && (*p == ',' || *p == '}')) && n < sizeof(val) - 1) val[n++] = *p++;
  while (n && val[n - 1] == ' ') n--;
  val[n] = 0;

  char po[8], num[KV_LEN + 24];
  byte lo = kv_clean(po, 7, c.post, false);
  int room = (int)(KV_LEN - 1) - lo;
  char *end = NULL;
  double x = n ? strtod(val, &end) : 0;
  if (!n || !strcmp(val, "unavailable") || !strcmp(val, "unknown") || !strcmp(val, "None")) {
    strcpy(num, "--");
  } else if (end && *end == 0 && c.dec < 4) {
    for (int d = c.dec; d >= 0; d--) {
      snprintf(num, sizeof(num), "%.*f", d, x);
      if (num[0] == '-' && atof(num) == 0) memmove(num, num + 1, strlen(num));    // geen "-0"
      if ((int)strlen(num) <= room) break;
    }
  } else {
    kv_clean(num, room, val, false);
  }
  if ((int)strlen(num) > room) num[room] = 0;
  char full[KV_LEN + 4];
  snprintf(full, sizeof(full), "%s%s", num, po);
  mqtt_value_set(slot, full);
}

// ---- tekens ----
// kleine tekens (3x5): het standaardlettertype plus % , / en °
static void kv_tinychar(byte x, byte y, char c) {
  static const byte T[4][3] = { { 0x13, 0x04, 0x19 }, { 0x01, 0x02, 0x00 }, { 0x03, 0x04, 0x18 }, { 0x18, 0x18, 0x00 } };
  int g = c == '%' ? 0 : c == ',' ? 1 : c == '/' ? 2 : c == '`' ? 3 : -1;
  if (g < 0) { ht1632_puttinychar(x, y, c); return; }
  for (byte col = 0; col < 3; col++)
    for (byte row = 0; row < 5; row++)
      plot(x + col, y + row, (T[g][col] & (16 >> row)) ? 1 : 0);
}

// grote tekens (5x7): kolom 'col' van teken c (bit 6 = bovenste rij)
static byte kv_bigcol(char c, byte col) {
  static const byte G[6][5] = {
    { 0x08, 0x08, 0x08, 0x08, 0x08 },      // -
    { 0x08, 0x08, 0x3E, 0x08, 0x08 },      // +
    { 0x62, 0x64, 0x08, 0x13, 0x23 },      // %
    { 0x00, 0x01, 0x03, 0x00, 0x00 },      // ,
    { 0x01, 0x06, 0x08, 0x30, 0x40 },      // /
    { 0x00, 0x70, 0x50, 0x70, 0x00 } };    // ° (hier als `)
  int g = c == '-' ? 0 : c == '+' ? 1 : c == '%' ? 2 : c == ',' ? 3 : c == '/' ? 4 : c == '`' ? 5 : -1;
  if (g >= 0) return G[g][col];
  int i = 0;
  if (c >= 'A' && c <= 'Z') i = c & 0x1F;
  else if (c >= 'a' && c <= 'z') i = (c - 'a') + 41;
  else if (c >= '0' && c <= '9') i = (c - '0') + 31;
  else if (c == '.') i = 27;
  else if (c == '\'') i = 28;
  else if (c == ':') i = 29;
  return pgm_read_byte_near(&myfont[i][col]);
}

// de kolommen van een tekst in het grote lettertype, 6 per teken (5 + 1 leeg); geeft het aantal terug
static int kv_build_cols(const char *s, byte *cols) {
  int n = 0;
  for (; *s && n + 6 <= KV_LEN * 6; s++) {
    for (byte col = 0; col < 5; col++) cols[n++] = kv_bigcol(*s, col);
    cols[n++] = 0;
  }
  return n;
}

static byte bigShown[48];

// teken regel 2 (rij 8..14) als 'shift' = de plek van tekstkolom 0 op het scherm; alleen wat verandert
static void kv_big_frame(const byte *cols, int ncols, int shift) {
  for (byte x = 0; x < 48; x++) {
    int c = (int)x - shift;
    byte v = (c >= 0 && c < ncols) ? cols[c] : 0;
    byte d = v ^ bigShown[x];
    for (byte row = 0; d && row < 7; row++)
      if (d & (64 >> row)) plot(x, 8 + row, (v & (64 >> row)) ? 1 : 0);
    bigShown[x] = v;
  }
}

static void kv_clear(byte x0, byte x1, byte y0, byte y1) {
  for (byte x = x0; x <= x1; x++)
    for (byte y = y0; y <= y1; y++) plot(x, y, 0);
}

// de klok: layout 1 = rechtsboven (met waarden), 0 = in het midden (zonder waarden)
static void kv_draw_time(byte layout) {
  byte hours = rtc[2] % 24;
  if (ampm) {
    if (hours > 12) hours -= 12;
    if (hours < 1) hours = 12;
  }
  byte y0 = layout ? 1 : 5;
  byte xh1 = layout ? 30 : 15, xh2 = layout ? 34 : 19, xc = layout ? 38 : 24, xm1 = layout ? 41 : 27, xm2 = layout ? 45 : 31;
  ht1632_puttinychar(xh1, y0, (ampm && hours < 10) ? ' ' : '0' + hours / 10);
  ht1632_puttinychar(xh2, y0, '0' + hours % 10);
  ht1632_puttinychar(xm1, y0, '0' + rtc[1] / 10);
  ht1632_puttinychar(xm2, y0, '0' + rtc[1] % 10);
  plot(xc, y0 + 1, 1);                                        // dubbele punt staat stil
  plot(xc, y0 + 3, 1);
}

// regel 1 links: het label (prefix) in het kleine lettertype
static void kv_draw_prefix(const char *pre) {
  char t[KV_PRE_MAX + 1];
  byte n = kv_clean(t, KV_PRE_MAX, pre, true);
  kv_clear(0, 28, 0, 6);
  for (byte i = 0; i < n; i++) kv_tinychar(i * 4, 1, t[i]);
}

// regel 2 in het kleine lettertype, midden op het scherm
static void kv_draw_tiny(const char *s) {
  byte n = strlen(s);
  if (n > KV_TINY_MAX) n = KV_TINY_MAX;
  kv_clear(0, 47, 8, 14);
  byte x0 = n ? (48 - (n * 4 - 1)) / 2 : 0;
  for (byte i = 0; i < n; i++) kv_tinychar(x0 + i * 4, 9, s[i]);
}

void waarden() {
  cls();
  set_next_date();
  static byte cols[KV_LEN * 6];
  byte layout = 255, mins = 100, shownSlot = 255, shownStyle = 255;
  bool shownMoves = true, scrolling = false, passDone = false;
  char shownTxt[KV_LEN] = "";
  unsigned long lastSwitch = 0, lastScroll = 0;
  int off = 0, ncols = 0;
  memset(bigShown, 0, sizeof(bigShown));

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) layout = 255;                      // scherm is gewist: alles opnieuw tekenen

    unsigned long now = millis();
    bool moves = !(ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_active()));
    byte active[KV_SLOTS], na = 0;
    for (byte i = 0; i < KV_SLOTS; i++)
      if ((vb.flags & VB_ON(i)) && kvText[i][0] && (vb.s[i].topic[0] || now - kvAt[i] < KV_STALE_MS)) active[na++] = i;   // eigen topic: nooit verouderd
    byte want = na ? 1 : 0;
    if (want != layout) {
      cls();
      layout = want;
      mins = 100;
      shownSlot = 255;
      shownStyle = 255;
      shownTxt[0] = 0;
      scrolling = false;
      memset(bigShown, 0, sizeof(bigShown));
    }
    if (mins != rtc[1]) { kv_draw_time(layout); mins = rtc[1]; }

    if (na) {
      byte style = vb.style ? 1 : 0;
      bool shownActive = false;
      for (byte k = 0; k < na; k++) if (active[k] == shownSlot) shownActive = true;
      byte pick = shownSlot;
      bool advance = false, reload = false;
      bool due = now - lastSwitch >= (unsigned long)vb.every * 1000UL;      // interval tussen de waarden verstreken
      if (passDone) {                                                       // scrollen: pas na een hele keer voorbij
        passDone = false;
        if (na > 1 && due) advance = true; else reload = true;
      }
      if (!shownActive) pick = active[0];
      else if (!scrolling && na > 1 && due) advance = true;
      if (advance && shownActive) {
        if (vb.flags & VB_RANDOM) {                                         // willekeurige volgorde
          byte r = random(0, na - 1);                                       // een van de andere waarden
          byte seen = 0;
          for (byte j = 0; j < na; j++) {
            if (active[j] == shownSlot) continue;
            if (seen++ == r) { pick = active[j]; break; }
          }
        } else {
          for (byte k = 0; k < na; k++)
            if (active[k] == shownSlot) { pick = active[(k + 1) % na]; break; }
        }
      }
      if (reload) shownTxt[0] = 0;
      bool textChanged = strcmp(shownTxt, kvText[pick]) != 0;
      if (pick != shownSlot || (textChanged && !scrolling) || style != shownStyle || moves != shownMoves) {
        if (pick != shownSlot) lastSwitch = now;
        shownSlot = pick;
        shownStyle = style;
        shownMoves = moves;
        strcpy(shownTxt, kvText[pick]);
        kv_draw_prefix(vb.s[pick].pre);
        kv_clear(0, 47, 8, 14);
        memset(bigShown, 0, sizeof(bigShown));
        scrolling = false;
        byte len = strlen(shownTxt);
        if (style == 0) {
          kv_draw_tiny(shownTxt);
        } else {
          ncols = kv_build_cols(shownTxt, cols);
          if (len <= KV_BIG_MAX) kv_big_frame(cols, ncols - 1, (48 - (ncols - 1)) / 2);
          else if (!moves) kv_big_frame(cols, ncols, 0);                       // niet scrollen: het begin van de tekst
          else { scrolling = true; off = 0; lastScroll = now; kv_big_frame(cols, ncols, 48); }
        }
      }
      if (scrolling && now - lastScroll >= 1000UL / vb.speed) {
        lastScroll = now;
        off++;
        kv_big_frame(cols, ncols, 48 - off);
        if (off >= 48 + ncols) { scrolling = false; passDone = true; }
      }
    }
    delay(1);
  }
  fade_down();
}
