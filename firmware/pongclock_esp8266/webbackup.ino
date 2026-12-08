// Back-up downloaden en terugzetten via de webpagina.

static String restoreData;
static bool restoreTooBig = false;

static void backup_line(const char *key, const char *value) {
  out(key); out("="); out(value); out("\r\n");
}
static void backup_line(const char *key, long value) {
  out(key); out("="); out(value); out("\r\n");
}

static void handle_backup() {
  if (!web_guard(false)) return;
  char file[64], b[64];
  snprintf(file, sizeof(file), "attachment; filename=\"%s-instellingen.txt\"", host_name());
  web.sendHeader(F("Content-Disposition"), (const char *)file);
  web.sendHeader(F("Cache-Control"), F("no-store"));
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
#if BOARD_CYD
  web.send(200, "text/plain; charset=utf-8", "");   // ESP32: send_P met lege tekst sluit het antwoord meteen af
#else
  web.send_P(200, PSTR("text/plain; charset=utf-8"), PSTR(""));
#endif
  page = "";
  page.reserve(1500);
  out(BACKUP_HEADER "\r\n# Zonder portal- en MQTT-wachtwoord\r\n");
  backup_line("naam", clock_name());
  backup_line("modus", (long)cfg.mode);
  backup_line("klok12", (long)cfg.ampm);
  backup_line("helderheid", (long)cfg.brightness);
  backup_line("random", (long)cfg.randomOn);
  backup_line("pongknipper", (long)ex.pongBlink);
  backup_line("autodatum", (long)ex.autoDate);
  backup_line("nieuwjaar", (long)!ex.nyOff);
  backup_line("randomminuten", (long)ex.randomMins);
  backup_line("randommasker", (long)(rmask_get() & RANDOM_MASK_ALL));
  backup_line("tijdzone", cfg.tz);
  backup_line("ntp", cfg.ntp);
  backup_line("slaap", (long)ex.sleepOn);
  backup_line("slaapsoort", (long)ex.sleepDim);
  backup_line("dimhelderheid", (long)ex.dimLevel);
  backup_line("slaapmeld", (long)ex.sleepNotify);
  hhmm(b, sizeof(b), ex.sleepStart); backup_line("slaapvan", b);
  hhmm(b, sizeof(b), ex.sleepEnd);   backup_line("slaaptot", b);
  backup_line("meldingstijl", (long)ex.notifyStyle);
  backup_line("iconenbewegen",         // 0 = nooit, 1 = buiten de slaapperiode, 2 = altijd
              (long)(ex.iconStill == ICON_MOVE_NEVER ? 0 : ex.iconStill == ICON_MOVE_DAY ? 1 : 2));
  backup_line("mqtthost", ex.mqttHost);
  backup_line("mqttpoort", (long)ex.mqttPort);
  backup_line("mqttgebruiker", ex.mqttUser);
  backup_line("dagenelke", (long)ex.eventsEvery);
  long count = 0;
  for (int i = 0; i < EVENT_COUNT; i++) if (ex.events[i].text[0]) count++;
  backup_line("aantaldagen", count);
  for (int i = 0; i < EVENT_COUNT; i++) {
    const Event &e = ex.events[i];
    if (!e.text[0]) continue;
    snprintf(b, sizeof(b), "%u-%u %s", e.day, e.month, e.text);
    backup_line("dag", b);
  }
  out("einde\r\n");
  flush_page(true);
  web.sendContent("");
}

// ontvangen van het bestand (in stukken)
static void upload_restore() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    restoreData = "";
    restoreTooBig = false;
  } else if (up.status == UPLOAD_FILE_WRITE && upload_allowed()) {
    if (restoreData.length() + up.currentSize > BACKUP_MAX) restoreTooBig = true;
    else for (size_t i = 0; i < up.currentSize; i++) restoreData += (char)up.buf[i];
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    restoreData = String();
  }
}

static void post_herstel() {
  if (!web_guard(true)) { restoreData = String(); return; }
  struct Copy { Settings c; Extra x; NameBlock n; };
  Copy *copy = new Copy{ cfg, ex, nm };                    // pas overnemen als alles klopt
  Settings &c = copy->c;
  Extra &x = copy->x;
  NameBlock &n = copy->n;
  int result = restoreTooBig ? -1 : backup_parse(restoreData.c_str(), NUM_DISPLAY_MODES, c, x, n);
  restoreData = String();
  restoreTooBig = false;
  if (result) {
    delete copy;
    char msg[100];
    if (result > 0) snprintf(msg, sizeof(msg), "Niets gewijzigd: regel %d van het bestand klopt niet.", result);
    else snprintf(msg, sizeof(msg), "Niets gewijzigd: %s.", result == -1 ? "dit is geen back-up van de klok" : "het bestand is niet compleet");
    result_page(msg, true);
    return;
  }
  // een wachtwoord hoort bij een broker en gebruiker: gaan die anders, dan vervalt het
  bool dropPw = ex.mqttPass[0] && (strcmp(x.mqttHost, ex.mqttHost) || strcmp(x.mqttUser, ex.mqttUser));
  if (dropPw) memset(x.mqttPass, 0, sizeof(x.mqttPass));
  bool rename = web.hasArg("naam") && strcmp(n.name, nm.name);
  bool randomChanged = c.randomOn != cfg.randomOn;
  mqtt_stop();
  cfg = c;
  ex = x;
  if (rename) nm = n;
  delete copy;
  ampm = cfg.ampm;
  brightness = cfg.brightness;
  random_mode = cfg.randomOn;
  sleepWake = false;
  settings_save();
  time_apply_settings();
  ht1632_sendcmd(0, HT1632_CMD_PWM + eff_brightness());
  ht1632_sendcmd(1, HT1632_CMD_PWM + eff_brightness());
  request_mode(cfg.mode);
  if (randomChanged) pendingRandomStart = random_mode;
  pendingRefresh = true;
  mqtt_reconfigure();
  char msg[180];
  int len = snprintf(msg, sizeof(msg), "Instellingen teruggezet.%s",
                     dropPw ? " Vul het MQTT-wachtwoord opnieuw in (broker of gebruiker is anders)." : "");
  if (rename) snprintf(msg + len, sizeof(msg) - len, " Nieuw webadres: http://%s.local", host_name());
  result_page(msg, false);
  if (rename) net_rename();
}
