// Verzoeken van knoppen/webpagina/MQTT, meldingen, speciale dagen, slaapstand en de Invader-modus.

// ---- verzoeken: worden door run_mode() uitgevoerd, zodat nooit midden in het tekenen iets verandert ----
void request_mode(int m)  { if (m >= 0 && m <= NUM_DISPLAY_MODES) pendingMode = m; }
void request_date()       { pendingDate = true; }
void request_ny_test()    { pendingNyTest = true; }
void apply_ny(bool on) {
  if (on == (ex.nyOff == 0)) return;
  ex.nyOff = on ? 0 : 1;
  settings_save();
}
void request_portal()     { pendingPortal = true; }
void request_restart()    { restartAt = millis() | 1; }

void request_notification(const char *raw) {
  static char t[MSG_MAX + 1];
  text_sanitize(raw, strlen(raw), t, sizeof(t));
  if (!t[0]) return;
  strlcpy(notifyText, t, sizeof(notifyText));
  notifyPending = true;                      // een nieuwere melding vervangt de oude
}

void apply_brightness(int b) {
  brightness = b;
  cfg.brightness = b;
  settings_save();
  ht1632_sendcmd(0, HT1632_CMD_PWM + eff_brightness());
  ht1632_sendcmd(1, HT1632_CMD_PWM + eff_brightness());
}

void apply_ampm(bool on) {
  ampm = on;
  cfg.ampm = on;
  settings_save();
  pendingRefresh = true;
}

void apply_random(bool on) {
  if (on == random_mode) return;
  random_mode = on;
  cfg.randomOn = on;
  settings_save();
  pendingRandomStart = on;
}

void apply_notify_style(byte s) {
  if (s >= NOTIFY_STYLES || s == ex.notifyStyle) return;
  ex.notifyStyle = s;
  settings_save();
}

void apply_icon_move(int how) {
  if (how < 0 || how >= ICON_MOVE_CHOICES || how == ex.iconStill) return;
  ex.iconStill = how;
  settings_save();
}

void apply_pong_blink(bool on) {
  if (on == (ex.pongBlink != 0)) return;
  ex.pongBlink = on;
  settings_save();
}

// lijst rond de klok (alleen zichtbaar op de CYD)
void apply_frame(byte style) {
  if (style >= FRAME_COUNT || style == wx._p[0]) return;
  wx._p[0] = style;
  settings_save();
#if BOARD_CYD
  cyd_set_frame(style);
#endif
}

#if BOARD_CYD
// kleur van de LED's op het scherm
void apply_led_color(byte c) {
  if (c >= LED_COLOR_COUNT || c == cy.ledColor) return;
  cy.ledColor = c;
  settings_save();
  cyd_set_color(c);
}

// actie bij een gebaar op het scherm (TACT_*); zolang niets is ingesteld de standaard
byte touch_act(byte g) {
  if (g >= TOUCH_GESTURES) return TACT_NONE;
  if (!(cy.touchSet & 1)) return TOUCH_ACT_DEFAULT[g];
  byte a = (cy.touchAct[g / 2] >> ((g & 1) * 4)) & 0x0F;
  return a < TACT_COUNT ? a : TOUCH_ACT_DEFAULT[g];
}

void apply_touch_act(byte g, byte a) {
  if (g >= TOUCH_GESTURES || a >= TACT_COUNT || a == touch_act(g)) return;
  byte all[TOUCH_GESTURES];
  for (byte i = 0; i < TOUCH_GESTURES; i++) all[i] = touch_act(i);
  all[g] = a;
  cy.touchAct[0] = all[0] | (all[1] << 4);
  cy.touchAct[1] = all[2] | (all[3] << 4);
  cy.touchSet |= 1;
  settings_save();
}

// tekst boven de klok: alleen gewone tekens (het lettertype van het scherm), spaties aan de randen weg
void apply_title(const char *in) {
  char t[TITLE_MAX + 1];
  byte n = 0;
  while (*in == ' ') in++;
  for (; *in && n < TITLE_MAX; in++) if ((uint8_t)*in >= 32 && (uint8_t)*in < 127) t[n++] = *in;
  while (n && t[n - 1] == ' ') n--;
  t[n] = 0;
  if (!strcmp(t, cy.title)) return;
  strcpy(cy.title, t);
  settings_save();
  cyd_set_title();
}
#endif

// modus Analoog: digitale klok erbij (bewaard in wx._p[1] bit 0, geldt voor alle borden)
void apply_analog_digital(bool on) {
  if (on == ana_digital()) return;
  wx._p[1] = on ? (wx._p[1] | 1) : (wx._p[1] & ~1);
  settings_save();
  anaRedraw = true;                      // analoog.ino: scherm opnieuw opbouwen
}

void apply_auto_date(bool on) {
  if (on == (ex.autoDate != 0)) return;
  ex.autoDate = on;
  settings_save();
}

void apply_random_mins(int mins) {
  if (mins < 1) mins = 1;
  if (mins > 1440) mins = 1440;
  if (mins == ex.randomMins) return;
  ex.randomMins = mins;
  settings_save();
  if (random_mode) set_next_random();   // nieuw interval meteen van kracht
}

void apply_random_mask(uint32_t mask) {
  mask &= RANDOM_MASK_ALL;
  if (!mask) mask = RANDOM_MASK_DEFAULT;   // nooit leeg
  if (mask == rmask_get()) return;
  rmask_set(mask);
  settings_save();
}

void apply_sleep_kind(int kind) {
  if (kind < 0 || kind >= SLEEP_KINDS || kind == ex.sleepDim) return;
  ex.sleepDim = kind;
  sleepWake = false;
  settings_save();
}

void apply_sleep(bool on) {
  ex.sleepOn = on;
  sleepWake = false;
  settings_save();
}

// ---- slaapstand ----
// binnen de slaapperiode? Zonder geldige tijd wordt nooit geslapen.
bool sleep_active() {
  if (!ex.sleepOn || !time_valid()) { sleepWake = false; return false; }
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  bool in = in_window(lt.tm_hour * 60 + lt.tm_min, ex.sleepStart, ex.sleepEnd);
  if (!in) sleepWake = false;                // volgende periode weer gewoon slapen
  return in;
}

// slaapperiode waarin de animaties stilstaan: bij "gedimd" blijft de klok gewoon zichtbaar en lopen
// alle modi (spelletjes, Pac-Man, icoontjes, Pong-score) dus door; bij scherm uit / klok klein niet
bool sleep_quiet() { return sleep_active() && ex.sleepDim != SLEEP_DIM; }

// eigen slaapscherm (scherm uit of klok klein; niet gedimd, en niet met een knop wakker gemaakt)
bool sleep_dark() { return sleep_active() && ex.sleepDim != SLEEP_DIM && !sleepWake; }

// Helderheid net met de balk ingesteld (lichtknop of "Licht" in het menu): in de slaapperiode blijft de klok
// dan op die helderheid tot de slaapperiode voorbij is (niet dimmen, geen eigen slaapscherm).
void bright_set_done() {
  if (sleep_active()) sleepWake = true;
}

byte eff_brightness() {
  if (brightPreview) return brightness; // balk loopt: ook het zelfherstel (keepalive) toont de balkwaarde
  if (alarmOn) return brightness;       // de timer moet opvallen
  if (sleep_active()) {
    if (ex.sleepDim == SLEEP_DIM) return sleepWake ? brightness : ex.dimLevel;  // wakker: helderheid ingesteld
    if (ex.sleepDim == SLEEP_SMALL && !sleepWake) return 0;     // zo min mogelijk licht
#if BOARD_CYD
    if (ex.sleepDim == SLEEP_OFF && !sleepWake) return 0;       // TFT: achtergrondlicht omlaag bij "scherm uit"
#endif
  }
  return brightness;
}

static bool notify_allowed() { return ex.sleepNotify || !sleep_active() || (ex.sleepDim != SLEEP_DIM && sleepWake); }

// ---- tekst op het scherm ----
static MsgLayout msgLayout;

// rand rond het scherm, zoals bij het opstarten
static void draw_box(bool on) {
  for (byte x = 0; x <= X_MAX; x++) { plot(x, 0, on); plot(x, 15, on); }
  for (byte y = 1; y < 15; y++) { plot(0, y, on); plot(X_MAX, y, on); }
}

// alles binnen de rand leegmaken (de rand blijft staan)
static void clear_inside() {
  for (byte x = 1; x < X_MAX; x++)
    for (byte y = 1; y < 15; y++) plot(x, y, 0);
}

// Stap van de bewegende icoontjes sinds 'start', of -1: stilstaand (nooit, of in de slaapperiode
// tenzij "altijd" gekozen is).
static int icon_tick(unsigned long start) {
  if (ex.iconStill == ICON_MOVE_NEVER || (ex.iconStill != ICON_MOVE_ALWAYS && sleep_quiet())) return -1;
  return (millis() - start) / ICON_TICK_MS % ICON_TICKS;
}

// icoontje: 7x7 bij grote letters, 5x5 bij kleine. tick -1 = de stilstaande tekening.
// Alle punten van het vak worden geschreven, dus opnieuw tekenen geeft geen geflikker.
static void draw_icon(byte x, byte y, uint8_t icon, bool big, int tick) {
  byte size = big ? 7 : 5;
  const uint8_t *art = big ? ICON_BIG[icon - 1] : ICON_TINY[icon - 1];
  if (tick >= 0) {
    uint8_t f = pgm_read_byte(big ? &ICON_BIG_SEQ[icon - 1][tick] : &ICON_TINY_SEQ[icon - 1][tick]);
    art = big ? ICON_BIG_FRAMES[f] : ICON_TINY_FRAMES[f];
  }
  for (byte row = 0; row < size; row++) {
    uint8_t bits = pgm_read_byte(art + row);
    for (byte col = 0; col < size; col++) plot(x + col, y + row, (bits >> (size - 1 - col)) & 1);
  }
}

// een regel tekst met icoontjes, gecentreerd. iconsOnly: alleen de icoontjes bijwerken.
static void draw_line(const char *s, byte y, bool big, int tick, bool iconsOnly) {
  int w = line_width(s, big);
  byte x = w < 48 ? (48 - w) / 2 : 0;
  for (; *s; x += char_advance(*s, big), s++) {
    if (is_icon(*s)) draw_icon(x, y, *s, big, tick);
    else if ((uint8_t)*s == ICON_FILL || iconsOnly) continue;
    else if (big) ht1632_putchar(x, y, *s);
    else ht1632_puttinychar(x, y, *s);
  }
}

// tekent een pagina op een leeg scherm (of leeg binnenvlak), of werkt alleen de icoontjes bij
static void draw_page(const MsgLayout &m, int page, int tick, bool iconsOnly) {
  if (m.big) {
    for (byte l = 0; l < m.lines; l++) draw_line(m.line[l], (m.lines == 1) ? 4 : l * 8, true, tick, iconsOnly);
    return;
  }
  int first = page * m.perPage;
  int n = m.lines - first;
  if (n > m.perPage) n = m.perPage;
  for (int l = 0; l < n; l++) {
    byte y = (n == 1) ? 5 : (n == 2) ? 2 + l * 7 : (l == 0 ? 0 : l == 1 ? 6 : 11);
    draw_line(m.line[first + l], y, false, tick, iconsOnly);
  }
}

static void show_page(const MsgLayout &m, int page, int tick) {
  cls();
  draw_page(m, page, tick, false);
}

static void restore_pwm() {
  ht1632_sendcmd(0, HT1632_CMD_PWM + eff_brightness());
  ht1632_sendcmd(1, HT1632_CMD_PWM + eff_brightness());
}

// Melding: eerst scherm leeg, dan 30 seconden in de gekozen stijl. Een knop sluit de melding.
void notify_run() {
  while (notifyPending) {
    notifyPending = false;
    byte style = ex.notifyStyle;             // geldt voor deze hele melding
    bool boxed = style != STYLE_BLINK;
    Serial.printf("melding (stijl %d): %s\n", style, notifyText);
    message_layout(notifyText, msgLayout, boxed);
    cls();
    restore_pwm();
    delay_service(500);
    unsigned long pageMs = NOTIFY_PAGE_MS;
    if (pageMs * msgLayout.pages > NOTIFY_MS) pageMs = NOTIFY_MS / msgLayout.pages;
    unsigned long start = millis();
    int shown = -1, tickShown = -1;
    bool boxShown = false;
    while (!notifyPending && !alarmOn && millis() - start < NOTIFY_MS) {
      if (buttons_now()) {                   // wegdrukken: niets anders openen
        wait_buttons_released();
        cls();
        return;
      }
      unsigned long t = millis() - start;
      bool phase = (t / NOTIFY_BLINK_MS) % 2 == 0;
      bool textOn = phase || style == STYLE_BOX || style == STYLE_BLINK_BOX;
      bool boxOn = boxed && (phase || style != STYLE_BLINK_BOX);
      if (boxOn != boxShown) { boxShown = boxOn; draw_box(boxOn); }
      int want = textOn ? (int)((t / pageMs) % msgLayout.pages) : -1;
      int tick = icon_tick(start);
      if (want != shown) {                   // alleen tekenen bij een wijziging: geen geflikker
        shown = want;
        tickShown = tick;
        if (boxed) clear_inside(); else cls();
        if (want >= 0) draw_page(msgLayout, want, tick, false);
      } else if (want >= 0 && tick != tickShown) {
        tickShown = tick;
        draw_page(msgLayout, want, tick, true);
      }
      get_time();
      delay(10);
    }
    if (alarmOn) {                           // de timer gaat voor: melding daarna alsnog tonen
      notifyPending = true;
      break;
    }
  }
  cls();
}

// Een regel uit Home Assistant verwerken: "30-11 tekst" voegt toe of wijzigt, "30-11" wist.
// Per datum blijft er dan een regel over. Het antwoord is de tekst voor Home Assistant.
static Event evWork[EVENT_COUNT];        // gedeeld werkgeheugen voor lijsten van speciale dagen (niet op de kleine stack)

const char *event_command(const char *in) {
  static char answer[96];
  Event (&list)[EVENT_COUNT] = evWork;
  while (*in == ' ') in++;
  int d = 0, m = 0, pos = 0;
  if (sscanf(in, "%2d%*1[-/]%2d%n", &d, &m, &pos) != 2 || pos <= 0 || (in[pos] && (uint8_t)in[pos] > ' '))
    return "Niet begrepen. Typ: 30-11 tekst";
  if (!date_valid(d, m)) return "Niet opgeslagen: die datum bestaat niet";

  const char *p = in + pos;
  while (*p && (uint8_t)*p <= ' ') p++;
  char text[EVENT_TEXT + 1];
  size_t len = strlen(p);
  while (len && (uint8_t)p[len - 1] <= ' ') len--;
  bool cut = len > EVENT_TEXT;
  if (cut) {                               // niet midden in een UTF-8 teken afbreken
    len = EVENT_TEXT;
    while (len && ((uint8_t)p[len] & 0xC0) == 0x80) len--;
  }
  for (size_t i = 0; i < len; i++) text[i] = (uint8_t)p[i] < ' ' ? ' ' : p[i];
  text[len] = 0;

  memset(list, 0, sizeof(list));
  int n = 0, found = 0;
  for (int i = 0; i < EVENT_COUNT; i++) {
    const Event &e = ex.events[i];
    if (!e.text[0]) continue;
    if (e.day == d && e.month == m) {
      if (!found++ && text[0]) {           // op dezelfde plek vervangen
        list[n].day = d; list[n].month = m;
        strlcpy(list[n].text, text, sizeof(list[n].text));
        n++;
      }
      continue;
    }
    list[n++] = e;
  }
  if (!text[0] && !found) {
    snprintf(answer, sizeof(answer), "%02d-%02d stond niet in de lijst", d, m);
    return answer;
  }
  if (text[0] && !found) {
    if (n >= EVENT_COUNT) return "Niet opgeslagen: de lijst is vol";
    list[n].day = d; list[n].month = m;
    strlcpy(list[n].text, text, sizeof(list[n].text));
    n++;
  }
  if (memcmp(ex.events, list, sizeof(list))) {   // alleen schrijven als er iets verandert
    memcpy(ex.events, list, sizeof(ex.events));
    settings_save();
  }
  snprintf(answer, sizeof(answer), "%02d-%02d %s%s%s", d, m, !text[0] ? "gewist" : found ? "gewijzigd" : "toegevoegd",
           cut ? " (tekst ingekort)" : "", text[0] && !ex.eventsEvery ? " - let op: tonen staat uit" : "");
  return answer;
}

// "Tonen" bij speciale dagen, vanuit Home Assistant
void apply_events_every(int minutes) {
  if (minutes == ex.eventsEvery) return;
  ex.eventsEvery = minutes;
  settings_save();
}

// Speciale dagen: elke X minuten (op seconde 20 of later, na de scorewissel van Pong).
bool events_run() {
  static long lastStamp = -1;
  if (!ex.eventsEvery || !time_valid()) return false;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  if (lt.tm_min % ex.eventsEvery || lt.tm_sec < 20) return false;
  long stamp = (long)lt.tm_yday * 1440 + lt.tm_hour * 60 + lt.tm_min;
  if (stamp == lastStamp) return false;
  lastStamp = stamp;

  bool any = false;
  for (int i = 0; i < EVENT_COUNT; i++) {
    const Event &e = ex.events[i];
    if (!e.text[0] || e.day != lt.tm_mday || e.month != lt.tm_mon + 1) continue;
    static char txt[MSG_MAX + 1];
    text_sanitize(e.text, strlen(e.text), txt, sizeof(txt));
    if (!txt[0]) continue;
    if (!any) fade_down();
    any = true;
    message_layout(txt, msgLayout);
    for (int p = 0; p < msgLayout.pages; p++) {
      unsigned long start = millis();
      int tickShown = icon_tick(start);
      show_page(msgLayout, p, tickShown);
      while (millis() - start < EVENT_PAGE_MS) {
        get_time();
        if (notifyPending) { cls(); return true; }
        if (buttons_now()) { wait_buttons_released(); cls(); return true; }
        int tick = icon_tick(start);
        if (tick != tickShown) { tickShown = tick; draw_page(msgLayout, p, tick, true); }
        delay(10);
      }
      // een melding kan msgLayout hebben overschreven: hierboven wordt dan eerst teruggekeerd
    }
  }
  if (any) cls();
  return any;
}

// Klok klein: uu:mm in het kleine lettertype (3x5), midden op het scherm.
static void small_clock() {
  byte hours = rtc[2];
  if (ampm) {
    if (hours > 12) hours -= 12;
    if (hours < 1) hours = 12;
  }
  ht1632_puttinychar(15, 5, (ampm && hours < 10) ? ' ' : '0' + hours / 10);
  ht1632_puttinychar(19, 5, '0' + hours % 10);
  ht1632_puttinychar(27, 5, '0' + rtc[1] / 10);
  ht1632_puttinychar(31, 5, '0' + rtc[1] % 10);
  plot(24, 6, 1);                                  // dubbele punt staat stil: geen afleiding
  plot(24, 8, 1);
}

// Slaapstand met eigen scherm: alleen een stilstaand puntje, of de kleine klok.
// Knop = wakker tot de volgende slaapperiode.
void sleep_run() {
  Serial.println(F("slaapstand"));
  fade_down();
  tiny_text(2, 5, "WELTERUSTEN");
  delay_service(3000);
  cls();
  int style = -1, shownMin = -1;
  bool redraw = true;
  while (sleep_dark() && !pendingPortal && !restartAt && !timer_busy()) {
    if (buttons_now()) { sleepWake = true; wait_buttons_released(); break; }
    if (notifyPending) {
      if (ex.sleepNotify) { notify_run(); redraw = true; }
      else notifyPending = false;
    }
    if (pendingMode >= 0) { set_clock_mode(pendingMode); pendingMode = -1; }
    if (pendingDate) { pendingDate = false; display_date(); redraw = true; }
    if (ex.sleepNotify && ny_run()) redraw = true;      // nieuwjaar ook in de slaapstand, als meldingen daar mogen
    pendingRefresh = false;
    get_time();
    if (style != ex.sleepDim) { style = ex.sleepDim; redraw = true; }   // gewijzigd via de webpagina
    if (redraw) {
      redraw = false;
      cls();
      restore_pwm();
      shownMin = -1;
      if (style != SLEEP_SMALL) {                  // stilstaand puntje: geen afleiding
        plot(X_MAX, Y_MAX, 1);                     // precies 1 punt, rechtsonder
      }
    }
    if (style == SLEEP_SMALL) {
      if (rtc[1] != shownMin) { shownMin = rtc[1]; small_clock(); }
    }
    delay(10);
  }
  cls();
  restore_pwm();
  if (random_mode) pendingRandomStart = true;    // anders kan het wisselmoment 's nachts gemist zijn
}

void set_clock_mode(byte m) {
  clock_mode = m;
  cfg.mode = m;
  settings_save();
}

// ---- Invader-modus: de tijd bovenaan, onderin loopt een Space Invader heen en weer ----
// Klassieke Space Invaders van 9 x 7 punten (bit 8 = links), twee houdingen
// (benen/armen wisselen). Types: 0 = squid, 1 = crab, 2 = octopus.
static const uint16_t critters[3][2][7] PROGMEM = {
  { // squid (bovenste rij in het originele spel)
    //   . . # . . . # . .
    //   . # # # # # # # .
    //   # # # # # # # # #
    //   # # . # # # . # #
    //   . # # # # # # # .
    //   . . # . . . # . .
    //   . # . . . . . # .
    { 0x044, 0x0FE, 0x1FF, 0x1BB, 0x0FE, 0x044, 0x082 },
    // zelfde, benen naar buiten
    { 0x044, 0x0FE, 0x1FF, 0x1BB, 0x0FE, 0x044, 0x101 } },
  { // crab (middelste rij)
    //   # . . . . . . . #
    //   . # . . . . . # .
    //   . # # # # # # # .
    //   # # . # # # . # #
    //   # # # # # # # # #
    //   . # # # # # # # .
    //   . . # . . . # . .
    { 0x101, 0x082, 0x0FE, 0x1BB, 0x1FF, 0x0FE, 0x044 },
    // benen naar buiten
    { 0x101, 0x082, 0x0FE, 0x1BB, 0x1FF, 0x0FE, 0x101 } },
  { // octopus (onderste rij)
    //   . . # # # # # . .
    //   . # # # # # # # .
    //   # # . # # # . # #
    //   # # # # # # # # #
    //   . # . # # # . # .
    //   # . . . . . . . #
    //   (leeg)
    { 0x03E, 0x0FF, 0x1BB, 0x1FF, 0x0AA, 0x101, 0x000 },
    // armen iets anders
    { 0x03E, 0x0FF, 0x1BB, 0x1FF, 0x0AA, 0x044, 0x000 } }
};

static void draw_critter(byte type, byte frame, int x, int dir) {
  for (byte row = 0; row < 7; row++) {
    uint16_t bits = pgm_read_word(&critters[type][frame][row]);
    for (int col = -1; col <= 9; col++) {          // een kolom extra aan beide kanten wist het spoor
      int sx = x + col;
      if (sx < 0 || sx > X_MAX) continue;
      bool on = false;
      if (col >= 0 && col < 9) on = bits & (1 << (dir > 0 ? 8 - col : col));
      plot(sx, 9 + row, on);
    }
  }
}

void invader() {
  cls();
  int shownMin = -1, shownSec = -1;
  byte type = random(0, 3);
  int dir = 1, x = -9;
  unsigned long lastStep = 0;
  unsigned int steps = 0;

  while (run_mode()) {
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }

    get_time();
    if (rtc[1] != shownMin) {
      shownMin = rtc[1];
      byte hours = rtc[2];
      if (hours > 12) hours = hours - ampm * 12;
      if (hours < 1) hours = hours + ampm * 12;
      ht1632_putchar(11, 0, hours < 10 ? (ampm ? ' ' : '0') : '0' + hours / 10);
      ht1632_putchar(17, 0, '0' + hours % 10);
      ht1632_putchar(25, 0, '0' + shownMin / 10);
      ht1632_putchar(31, 0, '0' + shownMin % 10);
    }
    if (rtc[0] != shownSec) {                      // dubbele punt knippert per seconde
      shownSec = rtc[0];
      plot(23, 2, !(shownSec & 1));
      plot(23, 4, !(shownSec & 1));
    }
    if (millis() - lastStep >= INVADER_STEP_MS) {
      lastStep = millis();
      draw_critter(type, (steps++ / 3) & 1, x, dir);
      x += dir;
      if (x > X_MAX + 2 || x < -11) {              // uit beeld: ander figuurtje terug
        dir = -dir;
        type = random(0, 3);
        x = dir > 0 ? -9 : X_MAX + 1;
      }
    }
    delay(10);
  }
  fade_down();
}

// Setup > Slaap: B wisselt aan/uit, A bevestigt; daarna begin- en einduur.
void set_sleep() {
  bool on = ex.sleepOn;
  show_text("Slaap", on ? "Aan" : "Uit");
  wait_buttons_released();
  while (!buttonA.uniquePress()) {
    if (buttonB.uniquePress()) { on = !on; show_text("Slaap", on ? "Aan" : "Uit"); }
    get_time();
    delay(10);
  }
  if (on) {
    int h1 = ex.sleepStart / 60, h2 = ex.sleepEnd / 60, n1, n2;
    do {
      n1 = set_value(5, h1, 0, 23);
      n2 = set_value(6, h2, 0, 23);
    } while (n1 == n2);
    if (n1 != h1) ex.sleepStart = n1 * 60;        // minuten van de webpagina blijven staan
    if (n2 != h2) ex.sleepEnd = n2 * 60;
    if (ex.sleepStart == ex.sleepEnd) ex.sleepEnd = (ex.sleepStart + 60) % 1440;
  }
  apply_sleep(on);
  cls();
}
