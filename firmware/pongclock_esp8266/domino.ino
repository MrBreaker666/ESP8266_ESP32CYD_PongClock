// Domino-modus: drie dominostenen. De eerste is het uur (1-12), de tweede de tientallen minuten
// en de derde de minuten. Het totaal aantal stippen op een steen is het getal; de stippen worden
// gelijk over de twee helften verdeeld (5 = 3 + 2, 12 = 6 + 6). Het uur is altijd 12-uurs.
// Er knippert niets: het beeld verandert alleen als de tijd verandert.

#define DOMINO_W   9            // breedte van een steen
#define DOMINO_X0  4            // linker rand van de eerste steen; tussenruimte 6, dus rechts ook 4

// stippen op een 3x3-raster: bit (rij * 3 + kolom); 0 = links boven
static const uint16_t DOMINO_PIPS[7] = {
  0,
  1 << 4,                                        // 1: midden
  (1 << 2) | (1 << 6),                           // 2: rechtsboven en linksonder
  (1 << 2) | (1 << 4) | (1 << 6),                // 3: diagonaal
  (1 << 0) | (1 << 2) | (1 << 6) | (1 << 8),     // 4: hoeken
  (1 << 0) | (1 << 2) | (1 << 4) | (1 << 6) | (1 << 8),   // 5: hoeken en midden
  (1 << 0) | (1 << 2) | (1 << 3) | (1 << 5) | (1 << 6) | (1 << 8)   // 6: twee rijen van drie
};

// een stip in het raster van een helft: kolommen 2, 4 en 6; rij 'r0', r0 + 2 en r0 + 4
static void domino_pips(byte ox, byte r0, byte count) {
  for (byte i = 0; i < 9; i++)
    if (DOMINO_PIPS[count] & (1 << i)) plot(ox + 2 + (i % 3) * 2, r0 + (i / 3) * 2, 1);
}

// getal 0-12 op een steen tekenen (de steen wordt eerst gewist en omlijnd)
static void domino_draw(byte ox, byte total) {
  for (byte x = 0; x < DOMINO_W; x++)
    for (byte y = 0; y <= Y_MAX; y++) plot(ox + x, y, 0);
  for (byte x = 1; x < DOMINO_W - 1; x++) {
    plot(ox + x, 0, 1);
    plot(ox + x, Y_MAX, 1);
  }
  for (byte y = 1; y < Y_MAX; y++) {
    plot(ox, y, 1);
    plot(ox + DOMINO_W - 1, y, 1);
  }
  for (byte x = 1; x < DOMINO_W - 1; x += 2) plot(ox + x, 7, 1);    // streepjes tussen de helften
  if (total > 12) total = 12;
  domino_pips(ox, 2, (total + 1) / 2);
  domino_pips(ox, 9, total / 2);
}

void domino_clock() {
  cls();
  set_next_date();
  byte mins = 100;                              // nooit gelijk aan rtc[1]: eerste keer tekenen

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) mins = 100;          // scherm is gewist: opnieuw tekenen

    if (mins != rtc[1]) {
      mins = rtc[1];
      byte hours = rtc[2] % 12;
      if (hours == 0) hours = 12;
      domino_draw(DOMINO_X0, hours);
      domino_draw(DOMINO_X0 + DOMINO_W + 6, mins / 10);
      domino_draw(DOMINO_X0 + 2 * (DOMINO_W + 6), mins % 10);
    }
    delay(20);
  }
  fade_down();
}
