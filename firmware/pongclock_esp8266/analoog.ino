// Modus Analoog (v15.97): een ronde wijzerplaat met uur- en minuutwijzer, met daarnaast de afkorting van de dag en
// de datum (dag-maand). Met de instelling "Analoog: digitale klok erbij" (webpagina en Home Assistant) staat de tijd
// er ook in cijfers bij.
//  - Wemos (48x16 LED's): wijzerplaat van 15x15 links (een ring met straal 7), rechts 32 kolommen tekst. Zonder
//    digitale klok: dag (5x7) boven, datum (5x7) onder. Met digitale klok: uu:mm (5x7) boven, dag en datum in het
//    kleine lettertype (3x5) onder. Een secondewijzer past niet op 15x15 punten.
//  - CYD en T-Deck: een grote wijzerplaat links op het scherm, getekend in de LED-kleur, rechts dezelfde tekst
//    (zie cyd_ana_* in cyd_display.h). Zodra iets anders LED's tekent (datum, melding, menu), schakelt het scherm
//    vanzelf terug naar het LED-paneel; daarna bouwt deze modus de wijzerplaat opnieuw op.
// Het beeld verandert alleen als de minuut verandert. Knop A = modusmenu, knop B = datum, zoals bij de andere modi.

#define ANA_C   7               // midden van de wijzerplaat (x en y) op het LED-paneel
#define ANA_TX  16              // eerste kolom van de tekst rechts

#if !BOARD_CYD
static void ana_line(int x0, int y0, int x1, int y1) {     // rechte lijn (Bresenham)
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  while (true) {
    plot(x0, y0, 1);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static void ana_hand(float deg, float len) {
  float a = deg * DEG_TO_RAD;
  ana_line(ANA_C, ANA_C, (int)lroundf(ANA_C + sinf(a) * len), (int)lroundf(ANA_C - cosf(a) * len));
}

static void ana_led_face(byte h, byte m) {
  for (byte x = 0; x < ANA_TX; x++)
    for (byte y = 0; y <= Y_MAX; y++) plot(x, y, 0);
  // ring met straal 7 (middelpuntalgoritme)
  int x = 0, y = 7, f = 1 - 7;
  while (x <= y) {
    const int px[8] = { x, -x, x, -x, y, -y, y, -y }, py[8] = { y, y, -y, -y, x, x, -x, -x };
    for (byte i = 0; i < 8; i++) plot(ANA_C + px[i], ANA_C + py[i], 1);
    x++;
    if (f < 0) f += 2 * x + 1;
    else { y--; f += 2 * (x - y) + 1; }
  }
  ana_hand(m * 6.0f, 6);                                   // minuutwijzer
  ana_hand((h % 12) * 30.0f + m * 0.5f, 4);                // uurwijzer
}

// twee cijfers in het 5x7-lettertype
static void ana_put2(byte x, byte y, byte v, bool blankZero) {
  ht1632_putchar(x, y, (blankZero && v < 10) ? ' ' : '0' + v / 10);
  ht1632_putchar(x + 6, y, '0' + v % 10);
}

static void ana_led_text(byte h, byte m) {
  for (byte x = ANA_TX; x <= X_MAX; x++)
    for (byte y = 0; y <= Y_MAX; y++) plot(x, y, 0);
  byte dow = rtc[3], date = rtc[4], month = rtc[5];
  if (ana_digital()) {
    byte hh = h;
    if (ampm) { hh %= 12; if (hh == 0) hh = 12; }
    byte x0 = ANA_TX + 3;                                   // "uu:mm" is 25 breed
    ana_put2(x0, 0, hh, ampm);
    plot(x0 + 12, 2, 1); plot(x0 + 12, 4, 1);               // dubbele punt, smal
    ana_put2(x0 + 14, 0, m, false);
    // "ZA 19-12" in het kleine lettertype (3x5, 4 per teken), 28 breed
    char t[9];
    snprintf(t, sizeof(t), "%c%c %02d-%02d", days[dow][1], days[dow][2], date, month);
    byte x = ANA_TX + 2;
    for (byte i = 0; t[i]; i++) {
      if (t[i] == ' ') { x += 1; continue; }
      ht1632_puttinychar(x, 10, t[i]);
      x += 4;
    }
  } else {
    ht1632_putchar(ANA_TX + 10, 0, days[dow][1]);           // "za", 11 breed, midden
    ht1632_putchar(ANA_TX + 16, 0, days[dow][2]);
    byte x0 = ANA_TX + 2;                                   // "19-12" is 27 breed
    ana_put2(x0, 8, date, false);
    for (byte i = 0; i < 3; i++) plot(x0 + 12 + i, 11, 1); // streepje
    ana_put2(x0 + 16, 8, month, false);
  }
}
#endif

void analog_clock() {
  Serial.println(F("modus: analoog"));
  cls();
  set_next_date();
  int shown = -1;                                          // minuut van de dag op het scherm; -1 = opnieuw tekenen
  anaRedraw = false;

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) shown = -1;                     // scherm is gewist: opnieuw tekenen
    if (anaRedraw) { anaRedraw = false; shown = -1; }
    int now = rtc[2] * 60 + rtc[1];
#if BOARD_CYD
    cyd_ana_show(now != shown);                            // tekent alles opnieuw als het LED-paneel er stond
    shown = now;
#else
    if (now != shown) {
      shown = now;
      ana_led_face(rtc[2], rtc[1]);
      ana_led_text(rtc[2], rtc[1]);
    }
#endif
    delay(50);
  }
  fade_down();
#if BOARD_CYD
  cyd_ana_leave();
#endif
}
