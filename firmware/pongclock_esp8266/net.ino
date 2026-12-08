// WiFi, webserver, mDNS en MQTT draaiend houden. net_service() wordt vaak aangeroepen en blokkeert niet
// (behalve kort bij een MQTT-verbindpoging).

static bool netServicesUp = false;

#if BOARD_CYD
static wifi_event_id_t wifiDropHandler = 0;
#define WIFI_DISCONNECT_REASON_ASSOC_LEAVE            WIFI_REASON_ASSOC_LEAVE
#define WIFI_DISCONNECT_REASON_NO_AP_FOUND            WIFI_REASON_NO_AP_FOUND
#define WIFI_DISCONNECT_REASON_4WAY_HANDSHAKE_TIMEOUT WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT
#define WIFI_DISCONNECT_REASON_HANDSHAKE_TIMEOUT      WIFI_REASON_HANDSHAKE_TIMEOUT
#define WIFI_DISCONNECT_REASON_AUTH_FAIL              WIFI_REASON_AUTH_FAIL
#define WIFI_DISCONNECT_REASON_ASSOC_FAIL             WIFI_REASON_ASSOC_FAIL
#define WIFI_DISCONNECT_REASON_BEACON_TIMEOUT         WIFI_REASON_BEACON_TIMEOUT
#else
static WiFiEventHandler wifiDropHandler;
#endif
static volatile int wifiReason = 0;       // laatste reden van de ESP voor geen verbinding (0 = geen)
static volatile unsigned int wifiDrops = 0;
static unsigned long wifiAttempt = 0;     // moment van de laatste verbindpoging
static unsigned long wifiDownSince = 0;   // 0 = verbonden (of nog niet bekeken)

#if BOARD_CYD
static void on_wifi_drop(WiFiEvent_t event, WiFiEventInfo_t info) {
  uint8_t reason = info.wifi_sta_disconnected.reason;
#else
static void on_wifi_drop(const WiFiEventStationModeDisconnected &e) {
  uint8_t reason = e.reason;
#endif
  if (reason == WIFI_DISCONNECT_REASON_ASSOC_LEAVE) return;   // zelf verbroken: niet interessant
  wifiReason = reason;
  wifiDrops++;
}

// Verbinden met het opgeslagen netwerk, op dezelfde manier als de portal dat doet (naam en
// wachtwoord opgeven). Met restart wordt eerst de radio helemaal uit- en weer aangezet.
static void wifi_connect_saved(bool restart) {
  char ssid[33], pass[65];
  if (!wifi_saved_credentials(ssid, pass)) return;

  WiFi.persistent(false);                     // niets in flash wijzigen
  if (restart) {
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_OFF);
    delay(200);
  }
#if BOARD_CYD
  plat_set_hostname(host_name());             // ESP32: voor WiFi.mode(), anders pas bij de volgende start
  WiFi.mode(WIFI_STA);                        // nooit een open accesspoint laten staan
#else
  WiFi.mode(WIFI_STA);                        // nooit een open accesspoint laten staan
  plat_set_hostname(host_name());
#endif
  WiFi.setAutoReconnect(true);
  wifiAttempt = millis();
  Serial.printf("wifi: verbinden met \"%s\"%s\n", ssid, restart ? " (radio opnieuw gestart)" : "");
  WiFi.begin(ssid, pass);
}

// korte uitleg bij de laatste foutcode (past op het scherm: hooguit 12 tekens)
const char *wifi_reason_text() {
  switch (wifiReason) {
    case 0:                                           return "TE TRAAG";
    case WIFI_DISCONNECT_REASON_NO_AP_FOUND:          return "NIET GEZIEN";
    case WIFI_DISCONNECT_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_DISCONNECT_REASON_HANDSHAKE_TIMEOUT:    return "SLEUTEL FOUT";
    case WIFI_DISCONNECT_REASON_AUTH_FAIL:
    case WIFI_DISCONNECT_REASON_ASSOC_FAIL:           return "GEWEIGERD";
    case WIFI_DISCONNECT_REASON_BEACON_TIMEOUT:       return "SIGNAAL WEG";
    default:                                          return "FOUT";
  }
}

static bool netRename = false;

// netwerknaam die bij de naam van de klok hoort
const char *host_name() {
  static char h[33];
  host_slug(clock_name(), h, sizeof(h));
  return h;
}

// na het wijzigen van de naam: pas uitvoeren als het antwoord van de webpagina verstuurd is
void net_rename() { netRename = true; }

void net_begin() {
  if (!wifiSaved) return;
#if BOARD_CYD
  if (!wifiDropHandler) wifiDropHandler = WiFi.onEvent(on_wifi_drop, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
#else
  if (!wifiDropHandler) wifiDropHandler = WiFi.onStationModeDisconnected(on_wifi_drop);
#endif
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.mode(WIFI_STA);                      // nooit een open accesspoint laten staan
    plat_set_hostname(host_name());
    WiFi.setAutoReconnect(true);
  } else {
    wifi_connect_saved(false);
  }
}

// Zelf blijven proberen: de ESP verbindt meestal vanzelf; lukt dat een minuut niet, dan
// beginnen we helemaal opnieuw.
void net_reconnect() {
  if (!wifiSaved) return;
  if (WiFi.status() == WL_CONNECTED) { wifiDownSince = 0; return; }
  unsigned long now = millis();
  if (!wifiDownSince) { wifiDownSince = now | 1; return; }
  if (now - wifiDownSince >= WIFI_RETRY_MS && now - wifiAttempt >= WIFI_RETRY_MS) wifi_connect_saved(true);
}

// Voor de captive portal: eigen webserver en MQTT stoppen (de portal gebruikt ook poort 80).
void net_stop() {
  if (!netServicesUp) return;
  mqtt_stop();
  web_stop();
  plat_mdns_stop();
  netServicesUp = false;
}

void net_service() {
  static bool busy = false;
  static unsigned long last = 0;
  timer_service();
  if (busy || millis() - last < 10) return;
  busy = true;
  last = millis();
  net_reconnect();
  if (wifiSaved && WiFi.status() == WL_CONNECTED) {
    if (!netServicesUp) {
      web_begin();
      if (MDNS.begin(host_name())) MDNS.addService("http", "tcp", 80);
      netServicesUp = true;
      if (!ntp_fresh()) time_apply_settings();   // WiFi kwam later: meteen de tijd ophalen
      Serial.print(F("webinterface: http://")); Serial.println(WiFi.localIP());
    }
    web_handle();
    if (netRename && netServicesUp) {
      netRename = false;
      plat_mdns_stop();
      plat_set_hostname(host_name());
      if (MDNS.begin(host_name())) MDNS.addService("http", "tcp", 80);
      mqtt_reconfigure();                       // Home Assistant krijgt de nieuwe naam
    }
    plat_mdns_update();
    mqtt_service();
  }
  busy = false;
}

// wachten terwijl netwerk en panelen doorlopen
void delay_service(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    get_time();
    delay(10);
  }
}

// waarom er geen WiFi is
void show_wifi_error(unsigned long ms) {
  char code[16];
  snprintf(code, sizeof(code), "CODE %d", wifiReason);
  const char *why = wifi_reason_text();
  Serial.printf("wifi: niet verbonden, code %d, status %d\n", wifiReason, (int)WiFi.status());
  cls();
  tiny_text(6, 0, "GEEN WIFI");
  tiny_text((48 - (strlen(why) * 4 - 1)) / 2, 6, why);
  tiny_text((48 - (strlen(code) * 4 - 1)) / 2, 11, code);
  unsigned long start = millis();
  while (millis() - start < ms && !buttons_now()) {
    ht1632_keepalive();
    delay(10);
  }
  wait_buttons_released();
  cls();
}

// IP-adres op het scherm
void show_address(unsigned long ms) {
  cls();
  if (WiFi.status() != WL_CONNECTED) {
    tiny_text(10, 5, "GEEN WIFI");
  } else {
    IPAddress ip = WiFi.localIP();
    char a[10], b[10];
    snprintf(a, sizeof(a), "%u.%u.", ip[0], ip[1]);
    snprintf(b, sizeof(b), "%u.%u", ip[2], ip[3]);
    tiny_text((48 - (strlen(a) * 4 - 1)) / 2, 2, a);
    tiny_text((48 - (strlen(b) * 4 - 1)) / 2, 9, b);
  }
  unsigned long start = millis();
  while (millis() - start < ms && !buttons_now()) {
    ht1632_keepalive();
    delay(10);
  }
  wait_buttons_released();
  cls();
}
