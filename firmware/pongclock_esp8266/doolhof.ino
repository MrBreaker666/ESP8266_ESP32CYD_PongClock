// Pac-Man-modus: de kleine klok (zoals in de slaapstand, met iets meer ruimte
// tussen de cijfers) midden in een eigen doolhof. Het doolhof loopt aan beide zijkanten open.
//
// Vóór elke nieuwe minuut (rond seconde 56) komt Pac-Man binnen via een opening aan de
// zijkant en eet de punten van de huidige tijd op. Zodra de minuut wisselt (of Pac-Man
// bijna/uit beeld is) worden de punten van de nieuwe tijd alweer een voor een getekend,
// bij voorkeur terwijl Pac-Man nog (deels) in beeld is. Geen lange lege gangen meer.
//
// Bij de overgang van :59 naar :00 komt er ook een spookje van de andere kant. Ze botsen
// in het midden. Soms eet Pac-Man het spookje (nieuw uur begint), soms wordt Pac-Man
// opgegeten en "sterft" hij. Daarna de nieuwe tijd.
// Af en toe komt er buiten de wissel ook een spookje door de opening. In de slaapperiode
// verandert de tijd zonder animatie.

#define MZ_STEP_MS      70      // Pac-Man: een punt per stap
#define MZ_GHOST_MS     90      // spookje: een punt per stap
#define MZ_WAIT_MS     200      // korte buffer na uit beeld (was 5000; nu bijna geen leeg scherm)
#define MZ_DOT_MS       55      // tussen twee nieuwe punten
#define MZ_START_SEC    56      // seconde waarop Pac-Man begint (later = nog in beeld bij nieuwe minuut)
#define MZ_PAC_W         8
#define MZ_GHOST_W       7
#define MZ_COLLIDE_MS   80      // snelheid tijdens botsing / sterf-animatie

// de muren: een kolom per getal, bit 0 = bovenste rij. Gang voor de tijd = rij 4 t/m 10.
static const uint16_t MZ_WALLS[48] PROGMEM = { 0x0808, 0x0808, 0x0808, 0x0808, 0xF800, 0x0800, 0x0808, 0x0808, 0x0808, 0x000F, 0x0008, 0x0808, 0x0808, 0x0808, 0xF800, 0x0800, 0x0808, 0x0808, 0x0808, 0x080F, 0x0008, 0x0008, 0x0808, 0xF800, 0xF800, 0x0808, 0x0008, 0x0008, 0x080F, 0x0808, 0x0808, 0x0808, 0x0800, 0xF800, 0x0808, 0x0808, 0x0808, 0x0008, 0x000F, 0x0808, 0x0808, 0x0808, 0x0800, 0xF800, 0x0808, 0x0808, 0x0808, 0x0808 };

// Pac-Man (8 x 5) kijkend naar rechts; 2 frames (mond open / half-dicht)
// bit (breedte-1) = linker kolom
static const uint16_t MZ_PAC[2][5] PROGMEM = {
  // mond open
  { 0x3C, 0x7E, 0x70, 0x7E, 0x3C },
  // mond half / bijna dicht
  { 0x3C, 0x7E, 0x7C, 0x7E, 0x3C }
};

// Pac-Man sterf-frames (van open naar "ogen" naar niets-achtig)
static const uint16_t MZ_PAC_DIE[4][5] PROGMEM = {
  { 0x3C, 0x7E, 0x7E, 0x7E, 0x3C },   // bijna dicht
  { 0x18, 0x3C, 0x3C, 0x3C, 0x18 },   // kleiner
  { 0x00, 0x18, 0x3C, 0x18, 0x00 },   // ogen / restje
  { 0x00, 0x00, 0x18, 0x00, 0x00 }    // laatste stip
};

// Spookje (7 x 5) kijkend naar rechts; 2 frames (benen wisselen)
static const uint16_t MZ_GHOST[2][5] PROGMEM = {
  // frame 0
  { 0x1C, 0x3E, 0x6B, 0x7F, 0x55 },
  // frame 1
  { 0x1C, 0x3E, 0x6B, 0x7F, 0x2A }
};

// de tijd als punten in 'img' (een bit per punt); uu:mm met 2 punten ruimte tussen de tekens
static byte mz_build_time(uint16_t *img) {
  get_time();                                 // altijd de actuele RTC, nooit een stale waarde
  memset(img, 0, 96);
  byte hours = rtc[2];
  if (hours > 23) hours = hours % 24;         // veiligheidsclip
  if (ampm) {
    if (hours > 12) hours -= 12;
    if (hours < 1) hours = 12;
  }
  static const byte xs[4] = { 13, 18, 26, 31 };
  byte minsNow = rtc[1];
  if (minsNow > 59) minsNow = minsNow % 60;
  byte digit[4] = { (byte)(hours / 10), (byte)(hours % 10), (byte)(minsNow / 10), (byte)(minsNow % 10) };
  for (byte n = 0; n < 4; n++) {
    if (n == 0 && ampm && hours < 10) continue;               // geen voorloopnul
    for (byte col = 0; col < 3; col++) {
      byte dots = pgm_read_byte_near(&mytinyfont[digit[n] + 31][col]);
      for (byte row = 0; row < 5; row++)
        if (dots & (16 >> row)) img[xs[n] + col] |= 1 << (5 + row);
    }
  }
  img[23] |= (1 << 6) | (1 << 8);                              // dubbele punt staat stil
  return minsNow;
}

// een kolom van het beeld: muren, tijd en eventueel Pac-Man of het spookje erboven op
static uint16_t mz_column(byte x, const uint16_t *timeImg, const MzSprite &s) {
  uint16_t m = pgm_read_word_near(&MZ_WALLS[x]) | timeImg[x];
  if (s.on && (int)x >= s.x && (int)x < s.x + s.w) {
    byte k = x - s.x;
    uint16_t bits = 0;
    for (byte r = 0; r < 5; r++) {
      uint16_t row = pgm_read_word_near(&s.rows[r]);
      if ((row >> (s.mirror ? k : s.w - 1 - k)) & 1) bits |= 1 << (s.y + r);
    }
    m = (m & ~(0x1F << s.y)) | bits;
  }
  return m;
}

// zelfde, maar met twee sprites (Pac + spook bij uurwisseling)
static uint16_t mz_column2(byte x, const uint16_t *timeImg, const MzSprite &a, const MzSprite &b) {
  uint16_t m = pgm_read_word_near(&MZ_WALLS[x]) | timeImg[x];
  for (byte i = 0; i < 2; i++) {
    const MzSprite &s = (i == 0) ? a : b;
    if (!s.on || (int)x < s.x || (int)x >= s.x + s.w) continue;
    byte k = x - s.x;
    uint16_t bits = 0;
    for (byte r = 0; r < 5; r++) {
      uint16_t row = pgm_read_word_near(&s.rows[r]);
      if ((row >> (s.mirror ? k : s.w - 1 - k)) & 1) bits |= 1 << (s.y + r);
    }
    m = (m & ~(0x1F << s.y)) | bits;
  }
  return m;
}

// alleen de gewijzigde punten naar het scherm sturen
static void mz_flush(const uint16_t *timeImg, uint16_t *shown, const MzSprite &s) {
  for (byte x = 0; x <= X_MAX; x++) {
    uint16_t img = mz_column(x, timeImg, s);
    uint16_t diff = img ^ shown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img >> y) & 1);
    shown[x] = img;
  }
}

static void mz_flush2(const uint16_t *timeImg, uint16_t *shown, const MzSprite &a, const MzSprite &b) {
  for (byte x = 0; x <= X_MAX; x++) {
    uint16_t img = mz_column2(x, timeImg, a, b);
    uint16_t diff = img ^ shown[x];
    for (byte y = 0; diff; y++, diff >>= 1)
      if (diff & 1) plot(x, y, (img >> y) & 1);
    shown[x] = img;
  }
}

void doolhof() {
  cls();
  set_next_date();
  static uint16_t timeImg[48], target[48], shown[48];
  memset(timeImg, 0, sizeof(timeImg));
  memset(shown, 0, sizeof(shown));

  // 0 = rust, 1 = Pac eet (gewone minuut), 2 = lege gangen,
  // 3 = nieuwe punten tekenen, 4 = uur: beiden lopen naar elkaar,
  // 5 = botsing / sterf- of eet-animatie
  byte state = 0;
  byte mins = 100;                              // nooit gelijk aan rtc[1]: eerste keer tekenen
  byte targetMin = 0, step = 0, cx = 0, cy = 0, lastSec = 255;
  bool hourChange = false;                      // deze wissel is :59 → :00
  bool pacWins = false;                         // true = Pac eet spook, false = Pac sterft
  bool drawRtl = false;                         // nieuwe tijd van rechts naar links tekenen
  MzSprite pac = { false, false, MZ_PAC_W, 5, 0, &MZ_PAC[0][0] };
  MzSprite gst = { false, false, MZ_GHOST_W, 5, 0, &MZ_GHOST[0][0] };
  unsigned long last = 0;
  unsigned long lastPac = 0;                    // aparte timer voor Pac-Man tijdens state 3

  while (run_mode()) {
    get_time();
    if (buttonA.uniquePress()) { switch_mode(); return; }
    if (buttonB.uniquePress()) { display_date(); fade_down(); return; }
    if (check_show_date()) {                    // scherm is gewist: tijd direct opnieuw tekenen
      mins = 100;
      state = 0;
      pac.on = false;
      gst.on = false;
      memset(shown, 0, sizeof(shown));
    }

    unsigned long now = millis();

    // ---- starten van de eet-animatie vóór de minuutwisseling ----
    if (state == 0 && !pac.on && !gst.on && mins == rtc[1] && !sleep_active()) {
      if (rtc[0] >= MZ_START_SEC && rtc[0] < 59) {
        // Pac-Man komt binnen
        bool right = random(0, 2);               // true = van links naar rechts
        pac.on = true;
        pac.mirror = !right;
        pac.w = MZ_PAC_W;
        pac.y = 5;
        pac.x = right ? -MZ_PAC_W : X_MAX + 1;
        pac.rows = &MZ_PAC[0][0];
        drawRtl = !right;                        // tekenrichting volgt eetrichting
        step = 0;
        last = 0;
        hourChange = (rtc[1] == 59);
        if (hourChange) {
          // spook van de andere kant
          gst.on = true;
          gst.mirror = right;                   // tegengestelde richting
          gst.w = MZ_GHOST_W;
          gst.y = 5;
          gst.x = right ? X_MAX + 1 : -MZ_GHOST_W;
          gst.rows = &MZ_GHOST[0][0];
          pacWins = random(0, 2);               // 50/50: Pac eet of sterft
          state = 4;
        } else {
          gst.on = false;
          state = 1;
        }
      }
    }

    // eerste keer, na slaap, of correctie: altijd de echte RTC-tijd tonen
    if (state == 0 && !pac.on && !gst.on && mins != rtc[1]) {
      targetMin = mz_build_time(target);
      if (mins == 100 || sleep_active() || hourChange) {
        // meteen de juiste tijd (geen animatie na uur-bug/correctie/slaap)
        memcpy(timeImg, target, sizeof(timeImg));
        mz_flush(timeImg, shown, pac);
        mins = targetMin;
        hourChange = false;
      }
    }

    // ---- state 1: gewone minuut, alleen Pac eet ----
    if (state == 1) {
      if (now - last >= MZ_STEP_MS) {
        last = now;
        pac.x += pac.mirror ? -1 : 1;
        step++;
        pac.rows = &MZ_PAC[(step >> 1) & 1][0];
        // alles voor de neus is opgegeten
        for (byte x = 0; x <= X_MAX; x++)
          if (pac.mirror ? (int)x >= pac.x + 1 : (int)x <= pac.x + MZ_PAC_W - 2) timeImg[x] = 0;
        mz_flush(timeImg, shown, pac);

        bool fullyOff = (pac.mirror ? pac.x <= -MZ_PAC_W : pac.x > X_MAX);
        bool minuteChanged = (mins != rtc[1]);

        // Start nieuwe tijd tekenen zodra minuut gewisseld is, terwijl Pac-Man nog in beeld kan zijn
        if (minuteChanged) {
          memset(timeImg, 0, sizeof(timeImg));   // restjes oude tijd weg
          targetMin = mz_build_time(target);
          cx = drawRtl ? 47 : 0;
          cy = 0;
          state = 3;
          last = now - MZ_DOT_MS;               // eerste punt meteen
          lastPac = now;                        // soepele overgang van Pac-Man-beweging
          // pac blijft aan; wordt in state 3 verder bewogen tot hij uit beeld is
        } else if (fullyOff) {
          pac.on = false;
          mz_flush(timeImg, shown, pac);
          state = 2;
          last = now;
        }
      }
    }

    // ---- state 4: uurwisseling, Pac en spook lopen naar elkaar ----
    else if (state == 4) {
      if (now - last >= MZ_STEP_MS) {
        last = now;
        pac.x += pac.mirror ? -1 : 1;
        gst.x += gst.mirror ? -1 : 1;
        step++;
        pac.rows = &MZ_PAC[(step >> 1) & 1][0];
        gst.rows = &MZ_GHOST[(step >> 1) & 1][0];
        // Pac eet de tijd op zijn pad
        for (byte x = 0; x <= X_MAX; x++)
          if (pac.mirror ? (int)x >= pac.x + 1 : (int)x <= pac.x + MZ_PAC_W - 2) timeImg[x] = 0;
        mz_flush2(timeImg, shown, pac, gst);

        // botsing? middens dicht bij elkaar
        int pacMid = pac.x + MZ_PAC_W / 2;
        int gstMid = gst.x + MZ_GHOST_W / 2;
        if (abs(pacMid - gstMid) <= 6) {
          state = 5;
          step = 0;
          last = now;
        }
        // veiligheidsnet: als ze elkaar missen, gewoon door
        if ((pac.mirror ? pac.x <= -MZ_PAC_W : pac.x > X_MAX) &&
            (gst.mirror ? gst.x <= -MZ_GHOST_W : gst.x > X_MAX)) {
          pac.on = false;
          gst.on = false;
          state = 2;
          last = now;
        }
      }
    }

    // ---- state 5: botsing-animatie ----
    else if (state == 5) {
      if (now - last >= MZ_COLLIDE_MS) {
        last = now;
        step++;
        if (pacWins) {
          // Pac eet het spook: spook flitst weg, Pac loopt het scherm uit
          if (step <= 4) {
            if (step & 1) gst.on = false; else gst.on = true;
            pac.rows = &MZ_PAC[(step >> 1) & 1][0];
          } else {
            gst.on = false;
            pac.rows = &MZ_PAC[(step >> 1) & 1][0];
            pac.x += pac.mirror ? -1 : 1;
            // doorlopen tot Pac echt van het scherm is
            if (pac.mirror ? pac.x <= -MZ_PAC_W : pac.x > X_MAX) {
              pac.on = false;
              state = 2;
              last = now;
            }
          }
        } else {
          // Pac sterft: sterf-frames, daarna loopt het spook het scherm uit
          if (step <= 4) {
            pac.rows = &MZ_PAC_DIE[step - 1][0];
            pac.w = MZ_PAC_W;
          } else if (step <= 8) {
            pac.on = false;
            static const uint8_t gy[4] = { 5, 4, 5, 6 };
            gst.y = gy[step & 3];
          } else {
            pac.on = false;
            gst.y = 5;
            gst.x += gst.mirror ? -1 : 1;
            gst.rows = &MZ_GHOST[(step >> 1) & 1][0];
            // doorlopen tot het spook echt van het scherm is
            if (gst.mirror ? gst.x <= -MZ_GHOST_W : gst.x > X_MAX) {
              gst.on = false;
              state = 2;
              last = now;
            }
          }
        }
        mz_flush2(timeImg, shown, pac, gst);
      }
    }

    // ---- state 2: korte wacht tot de nieuwe minuut (bijna geen leeg scherm meer) ----
    else if (state == 2) {
      // korte buffer; teken zo snel mogelijk als de minuut echt is omgegaan
      // (bij uurwisseling: wacht tot rtc[1] == 0 zodat rtc[2] het nieuwe uur is)
      bool waited = (now - last >= MZ_WAIT_MS);
      bool minuteChanged = (mins != rtc[1]);
      bool hourReady = !hourChange || (rtc[1] == 0);
      if (waited && minuteChanged && hourReady) {
        // timeImg moet leeg zijn vóór het tekenen van de nieuwe tijd
        memset(timeImg, 0, sizeof(timeImg));
        targetMin = mz_build_time(target);
        cx = drawRtl ? 47 : 0;
        cy = 0;
        state = 3;
        last = now - MZ_DOT_MS;                 // eerste punt meteen
        lastPac = now;
      } else if (waited && !minuteChanged && rtc[0] >= 58) {
        // bijna om: nog even wachten op de echte wissel (geen teken met oude tijd)
      } else if (waited && minuteChanged && hourChange && rtc[1] != 0) {
        // uur-animatie liep door in de nieuwe minuut maar nog niet :00 - toch tekenen
        memset(timeImg, 0, sizeof(timeImg));
        targetMin = mz_build_time(target);
        cx = drawRtl ? 47 : 0;
        cy = 0;
        state = 3;
        last = now - MZ_DOT_MS;
        lastPac = now;
      }
    }

    // ---- state 3: nieuwe punten een voor een (richting volgt Pac-Man) ----
    // Pac-Man kan hier nog in beeld zijn en loopt dan parallel verder het scherm uit
    else if (state == 3) {
      // eventueel Pac-Man verder laten lopen terwijl de nieuwe tijd verschijnt
      if (pac.on && (now - lastPac >= MZ_STEP_MS)) {
        lastPac = now;
        pac.x += pac.mirror ? -1 : 1;
        step++;
        pac.rows = &MZ_PAC[(step >> 1) & 1][0];
        if (pac.mirror ? pac.x <= -MZ_PAC_W : pac.x > X_MAX) {
          pac.on = false;
        }
        // flush gebeurt hieronder of bij de volgende dot
      }

      if (now - last >= MZ_DOT_MS) {
        last = now;
        bool found = false;
        if (drawRtl) {
          while ((int)cx >= 0 && !found) {
            while (cy < 16 && !found) {
              if ((target[cx] >> cy) & 1) found = true; else cy++;
            }
            if (!found) { if (cx == 0) break; cx--; cy = 0; }
          }
        } else {
          while (cx < 48 && !found) {
            while (cy < 16 && !found) {
              if ((target[cx] >> cy) & 1) found = true; else cy++;
            }
            if (!found) { cx++; cy = 0; }
          }
        }
        if (found) {
          timeImg[cx] |= 1 << cy;
          cy++;
          mz_flush(timeImg, shown, pac);
        } else {
          // animatie klaar: forceer exact de actuele RTC-tijd (voorkomt verkeerd uur)
          get_time();
          targetMin = mz_build_time(target);
          memcpy(timeImg, target, sizeof(timeImg));
          pac.on = false;                       // zeker uit beeld
          mz_flush(timeImg, shown, pac);
          mins = targetMin;
          hourChange = false;
          state = 0;
        }
      } else if (pac.on) {
        // tussentijds Pac-Man-beweging tonen zonder te wachten op volgende dot
        mz_flush(timeImg, shown, pac);
      }
    }

    // ---- af en toe een los spookje buiten de wissel ----
    else if (state == 0 && !pac.on && !gst.on && mins == rtc[1] && !sleep_active()) {
      if (rtc[0] != lastSec) {
        lastSec = rtc[0];
        // niet te dicht bij de start van de eet-animatie
        if (rtc[0] >= 4 && rtc[0] <= 40 && random(0, 120) == 0) {
          bool right = random(0, 2);
          gst.on = true;
          gst.mirror = !right;
          gst.w = MZ_GHOST_W;
          gst.x = right ? -MZ_GHOST_W : X_MAX + 1;
          gst.y = 5;
          gst.rows = &MZ_GHOST[0][0];
          step = 0;
          last = 0;
        }
      }
    } else if (gst.on && state == 0) {
      if (now - last >= MZ_GHOST_MS) {
        last = now;
        gst.x += gst.mirror ? -1 : 1;
        step++;
        gst.rows = &MZ_GHOST[(step >> 1) & 1][0];
        static const uint8_t gy[4] = { 5, 4, 5, 6 };
        gst.y = gy[(step >> 2) & 3];
        if (gst.mirror ? gst.x <= -MZ_GHOST_W : gst.x > X_MAX) gst.on = false;
        mz_flush(timeImg, shown, gst);
      }
    }

    delay(1);
  }
  fade_down();
}
