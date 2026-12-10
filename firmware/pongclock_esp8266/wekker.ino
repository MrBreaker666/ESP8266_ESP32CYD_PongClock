// Timer: aftellen op het scherm; is de tijd om, dan "TIJD" met een knipperende rand.
// Bovenaan blijft de klok staan: "TIMER" links en rechts de tijd als uu:mm.
// Telt met millis(), dus onafhankelijk van NTP. Niet bewaard na een herstart.

bool timer_busy() { return timerOn || alarmOn; }

// seconden tot nul (naar boven afgerond)
long timer_remaining() {
  if (!timerOn) return 0;
  unsigned long gone = millis() - timerStartMs;
  return gone >= timerDurMs ? 0 : (long)((timerDurMs - gone + 999) / 1000);
}

// start (seconden > 0) of stop (0)
void request_timer(long seconds) {
  if (seconds > TIMER_MAX_MIN * 60L) return;
  alarmOn = false;
  timerOn = seconds > 0;
  if (timerOn) {
    timerStartMs = millis();
    timerDurMs = seconds * 1000UL;
    timerSerial++;
  }
}

// Bijwerken vanuit een timer die elders loopt. Die loopt nooit precies gelijk: rond het einde
// maakt de klok zelf de laatste seconden en het alarm af.
void request_timer_sync(long seconds) {
  if (alarmOn && seconds <= TIMER_SYNC_END) return;
  if (timerOn) {
    long left = timer_remaining();
    if (seconds == 0 && left <= TIMER_SYNC_END) return;
    if (seconds > 0 && labs(left - seconds) <= 2) return;      // loopt al gelijk
  }
  request_timer(seconds);
}

// vaak aangeroepen (ook tijdens menu's): zet de wekker op "tijd is om"
void timer_service() {
  if (timerOn && millis() - timerStartMs >= timerDurMs) {
    timerOn = false;
    alarmOn = true;
    timerSerial++;
  }
}

static void timer_header(byte y) {
  byte hours = rtc[2];
  if (ampm) {
    if (hours > 12) hours -= 12;
    if (hours < 1) hours = 12;
  }
  tiny_text(3, y, "TIMER");
  ht1632_puttinychar(28, y, (ampm && hours < 10) ? ' ' : '0' + hours / 10);
  ht1632_puttinychar(32, y, '0' + hours % 10);
  plot(36, y + 1, 1);                          // dubbele punt staat stil
  plot(36, y + 3, 1);
  ht1632_puttinychar(38, y, '0' + rtc[1] / 10);
  ht1632_puttinychar(42, y, '0' + rtc[1] % 10);
}

static void timer_text(const char *t, byte y) {
  byte len = strlen(t);
  byte x = (48 - (len * 6 - 1)) / 2;
  for (byte i = 0; i < len; i++) ht1632_putchar(x + i * 6, y, t[i]);
}

// Neemt het scherm over tot de wekker gestopt of afgelopen is.
// Tijdens het aftellen: knop vasthouden = stoppen.
void timer_run() {
  TOUCH_DIRECT();                     // CYD: vasthouden = stoppen, dus geen lang aanraken voor Home Assistant
  unsigned long alarmShown = 0;
  int drawnClock = -1;                // tijd in de bovenste regel
  long drawn = -1;                    // wat er nu op het scherm staat (-1 = opnieuw tekenen)
  int drawnLen = 0, drawnBar = -1;
  int bellTick = -1;                  // stap van de luidende belletjes
  unsigned int serial = timerSerial - 1;
  cls();
  while (timer_busy() && !restartAt && !pendingPortal) {
    get_time();                       // houdt ook netwerk en wekker bij
    if (serial != timerSerial) {      // gestart, opnieuw gestart of afgelopen
      serial = timerSerial;
      drawn = -1;
      alarmShown = millis();
      cls();
      restore_pwm();
    }
    if (pendingMode >= 0) { set_clock_mode(pendingMode); pendingMode = -1; }
    pendingDate = false;
    pendingRefresh = false;
    if (notifyPending && !alarmOn) {  // tijdens "tijd is om" wacht een melding even
      if (notify_allowed()) { notify_run(); drawn = -1; cls(); continue; }
      notifyPending = false;
    }

    if (buttons_now()) {
      if (alarmOn) { alarmOn = false; wait_buttons_released(); break; }
      unsigned long held = millis();
      while (buttons_now() && millis() - held < TIMER_HOLD_MS) { get_time(); delay(10); }
      if (buttons_now()) {            // vastgehouden: stoppen
        request_timer(0);
        cls();
        timer_text("STOP", 4);
        wait_buttons_released();
        delay_service(800);
        break;
      }
    }
    int clockNow = rtc[2] * 60 + rtc[1];

    if (alarmOn) {
      unsigned long t = millis() - alarmShown;
      if (t >= TIMER_ALARM_MS) { alarmOn = false; break; }
      long phase = (t / NOTIFY_BLINK_MS) % 2 == 0;
      int tick = icon_tick(alarmShown);
      if (drawn < 0) timer_text("TIJD", 8);
      if (drawn < 0 || tick != bellTick) {
        bellTick = tick;
        draw_icon(3, 8, 1, true, tick);     // belletjes links en rechts
        draw_icon(38, 8, 1, true, tick);
      }
      if (drawn < 0 || clockNow != drawnClock) { drawnClock = clockNow; timer_header(2); }
      if (phase != drawn) { drawn = phase; draw_box(phase); }
    } else if (timerOn) {
      long left = timer_remaining();
      if (drawn >= 0 && clockNow != drawnClock) { drawnClock = clockNow; timer_header(0); }
      if (left != drawn) {
        char t[10];
        snprintf(t, sizeof(t), "%ld:%02ld", left / 60, left % 60);
        if ((int)strlen(t) != drawnLen) { cls(); drawn = -1; drawnLen = strlen(t); }
        if (drawn < 0) { drawnBar = -1; drawnClock = -1; }
        if (clockNow != drawnClock) { drawnClock = clockNow; timer_header(0); }
        drawn = left;
        timer_text(t, 6);
        int bar = (int)(((uint64_t)left * 1000 * 48 + timerDurMs - 1) / timerDurMs);
        if (bar > 48) bar = 48;
        if (bar != drawnBar) {
          drawnBar = bar;
          for (int x = 0; x <= X_MAX; x++) plot(x, 15, x < bar);
        }
      }
    }
    delay(10);
  }
  cls();
  restore_pwm();
}
