// Captive portal (WiFiManager): netwerk kiezen en instellingen aanpassen via de telefoon.

void wifi_update_saved() {
  struct station_config c;
  wifiSaved = wifi_station_get_config_default(&c) && c.ssid[0] != 0;
}

// Wist alleen de WiFi-gegevens; instellingen en portalwachtwoord blijven.
void wifi_erase() {
  Serial.println(F("WiFi-gegevens wissen"));
  net_stop();
  WiFi.mode(WIFI_STA);
  delay(100);
  WiFi.persistent(true);
  WiFi.disconnect(false, true);
  delay(100);
  WiFi.persistent(false);
  WiFi.mode(WIFI_OFF);
  wifi_update_saved();
}

static int param_int(const char *v, int lo, int hi, int fallback) {
  if (!v || !isDigit(v[0])) return fallback;
  int n = atoi(v);
  return (n < lo || n > hi) ? fallback : n;
}

// keuzelijst voor de tijdzone, als eigen stukje HTML in de portal
static String portal_zone_html() {
  bool autoDst;
  int zone = tz_find(cfg.tz, &autoDst);
  String h;
  h += F("<br/><label for='zone'>Tijdzone</label><select id='zone' name='zone' style='width:100%;padding:5px'>");
  if (zone < 0) h += F("<option value='-1' selected>Eigen instelling (niet wijzigen)</option>");
  int s = 0;                                  // korte lijst, aangevuld met de huidige keuze
  for (int i = 0; i < TIME_ZONE_COUNT; i++) {
    bool inShort = s < TZ_SHORT_COUNT && TZ_SHORT[s] == i;
    if (inShort) s++;
    if (!inShort && i != zone) continue;
    TimeZoneChoice z = tz_get(i);
    h += F("<option value='"); h += String(i); h += (i == zone) ? F("' selected>") : F("'>");
    h += z.label; h += F("</option>");
  }
  h += F("</select><br/><br/><input type='checkbox' id='zomer' name='zomer' style='width:auto'");
  if (autoDst) h += F(" checked");
  h += F("> <label for='zomer'>Automatisch zomer-/wintertijd</label><br/>"
         "<small>Alle tijdzones staan op de webpagina van de klok.</small><br/>");
  String exact(h.c_str());                    // exact formaat: de portal houdt deze tekst vast zolang hij open is
  return exact;
}

void run_portal() {
  net_stop();                         // de portal gebruikt zelf poort 80

  char apPw[sizeof(cfg.portalPw)];
  strlcpy(apPw, cfg.portalPw, sizeof(apPw));
  bool hasPw = strlen(apPw) >= 8;

  char vAmpm[2], vBright[3];
  snprintf(vAmpm, sizeof(vAmpm), "%d", ampm ? 1 : 0);
  snprintf(vBright, sizeof(vBright), "%d", brightness);

  WiFiManager wm;
  wm.setDebugOutput(false);
  wm.setTitle("Pong Clock");
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(PORTAL_TIMEOUT_S);
  wm.setConnectTimeout(15);
  wm.setSaveConnectTimeout(15);
  std::vector<const char *> menu = {"wifi", "exit"};
  wm.setMenu(menu);

  String zoneHtml = portal_zone_html();      // moet blijven bestaan zolang de portal open is
  WiFiManagerParameter pTz(zoneHtml.c_str());
  WiFiManagerParameter pNtp("ntp", "NTP-server", cfg.ntp, sizeof(cfg.ntp) - 1);
  WiFiManagerParameter pAmpm("ampm", "Klok: 0 = 24 uur, 1 = 12 uur", vAmpm, 1, "type='number' min='0' max='1'");
  WiFiManagerParameter pBright("bright", "Helderheid (0-15)", vBright, 2, "type='number' min='0' max='15'");
  WiFiManagerParameter pPw("appw",
    hasPw ? "Nieuw portalwachtwoord (leeg = ongewijzigd)" : "Kies een portalwachtwoord (min. 8 tekens)",
    "", sizeof(cfg.portalPw) - 1,
    hasPw ? "type='password' minlength='8'" : "type='password' minlength='8' required");
  wm.addParameter(&pTz);
  wm.addParameter(&pNtp);
  wm.addParameter(&pAmpm);
  wm.addParameter(&pBright);
  wm.addParameter(&pPw);

  wm.setSaveParamsCallback([&]() {
    if (wm.server && wm.server->hasArg("zone")) {
      long zone = parse_int(wm.server->arg("zone").c_str(), 0, TIME_ZONE_COUNT - 1, -1);
      if (zone >= 0) tz_string(zone, wm.server->hasArg("zomer"), cfg.tz, sizeof(cfg.tz));
    }
    if (strlen(pNtp.getValue())) strlcpy(cfg.ntp, pNtp.getValue(), sizeof(cfg.ntp));
    ampm = param_int(pAmpm.getValue(), 0, 1, ampm);
    brightness = param_int(pBright.getValue(), 0, 15, brightness);
    if (strlen(pPw.getValue()) >= 8) strlcpy(cfg.portalPw, pPw.getValue(), sizeof(cfg.portalPw));
    cfg.ampm = ampm;
    cfg.brightness = brightness;
    settings_save();
    ht1632_sendcmd(0, HT1632_CMD_PWM + brightness);
    ht1632_sendcmd(1, HT1632_CMD_PWM + brightness);
    Serial.println(F("portal: instellingen opgeslagen"));
  });

  cls();
  tiny_text(10, 0, "WIFI AP");
  tiny_text(6, 6, "PONGCLOCK");
  tiny_text(12, 11, "-SETUP");
  Serial.printf("portal open: netwerk %s (%s), vrij geheugen %u, grootste blok %u\n", PORTAL_AP_NAME, hasPw ? "met wachtwoord" : "open",
                (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxFreeBlockSize());
  wait_buttons_released();

  wm.startConfigPortal(PORTAL_AP_NAME, hasPw ? apPw : nullptr);
  while (wm.getConfigPortalActive()) {
    wm.process();
    ht1632_keepalive();
    if (buttons_now()) {              // knop indrukken = portal sluiten
      wm.stopConfigPortal();
      break;
    }
    delay(5);
  }
  wait_buttons_released();

  WiFi.persistent(false);             // WiFiManager zet dit weer aan
  wifi_update_saved();
  if (wifiSaved) net_begin();         // gewoon verder als WiFi-client
  else WiFi.mode(WIFI_OFF);
  time_apply_settings();
  Serial.println(F("portal gesloten"));
  cls();
}
