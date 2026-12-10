// Startscherm: kort na het inschakelen een knop 3 seconden vasthouden.
// ESP8266: niet al vasthouden bij het inschakelen: D3 en D4 zijn opstartpinnen.
// CYD: A = linkerhelft van het scherm, B = rechterhelft. A+B kan niet met resistieve touch (1 punt);
// daarvoor telt de BOOT-knop op het bord als A+B (pas indrukken als het startscherm er staat).
// Na het opstarten is de BOOT-knop voor de helderheid (helderheid_service() in hadash.ino).

static void tiny_text(byte x, byte y, const char *t) {
  for (byte i = 0; t[i]; i++) ht1632_puttinychar(x + i * 4, y, t[i]);
}

static byte buttons_now() {
#if BOARD_CYD
  if (!touchLongOk && boot_button_pressed()) return BOOT_SETUP | BOOT_WIFI;   // daarna is BOOT voor de helderheid
#endif
  return (buttonA.isPressed() ? BOOT_SETUP : 0) | (buttonB.isPressed() ? BOOT_WIFI : 0);
}

// wacht tot beide knoppen los zijn (incl. contactdender)
static void wait_buttons_released() {
  unsigned long released = millis();
  while (millis() - released < 80) {
    if (buttons_now()) released = millis();
    ht1632_keepalive();
    delay(5);
  }
}

static void boot_menu_screen() {
  cls();
  tiny_text(6, 0,  "A   SETUP");
  tiny_text(6, 6,  "B   WIFI");
#if BOARD_CYD
  tiny_text(2, 11, "BOOT RESET");      // BOOT-knop = A+B
#else
  tiny_text(6, 11, "A+B RESET");
#endif
}

byte boot_menu() {
  cls();
  tiny_text(4, 5, "HOLD 3 SEC");
  delay(1500);
  boot_menu_screen();

  byte held = 0;                      // combinatie die nu wordt vastgehouden
  unsigned long holdStart = 0;
  byte bar = 0;
  unsigned long windowStart = millis();

  while (held || millis() - windowStart < BOOT_WINDOW_MS) {
    byte now = buttons_now();
    if (now != held) {                // andere combinatie: opnieuw tellen
      delay(30);
      now = buttons_now();
      if (now != held) {
        held = now;
        holdStart = millis();
        bar = 0;
        if (held) {
          const char *name = (held == BOOT_SETUP) ? "SETUP" : (held == BOOT_WIFI) ? "WIFI" : "RESET";
          cls();
          tiny_text((48 - (strlen(name) * 4 - 1)) / 2, 5, name);
        } else {
          boot_menu_screen();         // losgelaten: geannuleerd
          windowStart = millis();
        }
      }
    }
    if (held) {
      unsigned long t = millis() - holdStart;
      byte target = (t >= BOOT_HOLD_MS) ? 48 : (t * 48) / BOOT_HOLD_MS;
      while (bar < target) { plot(bar, 14, 1); plot(bar, 15, 1); bar++; }
      if (t >= BOOT_HOLD_MS) {
        Serial.printf("startscherm: keuze %d\n", held);
        wait_buttons_released();
        cls();
        return held;
      }
    }
    ht1632_keepalive();
    delay(10);
  }
  cls();
  return BOOT_NONE;
}

// Wist instellingen, portalwachtwoord en WiFi-gegevens en herstart.
void factory_reset() {
  Serial.println(F("fabrieksreset"));
  show_text("Reset", "");
  wifi_erase();
  defaults_all();
  settings_save();
#if BOARD_CYD
  hd_erase();                         // Home Assistant-scherm: adres, token en pagina's
#endif
  delay(1500);
  wait_buttons_released();            // een ingedrukte knop bij herstart geeft programmeerstand
  ESP.restart();
}
