// MQTT voor Home Assistant (automatische ontdekking). Staat uit zolang er geen broker is ingevuld.

static WiFiClient mqttSock;
static PubSubClient mqtt(mqttSock);
static unsigned long mqttLastTry = 0;
static unsigned long mqttPause = 0;
static const unsigned long MQTT_PAUSE_MIN = 5000UL, MQTT_PAUSE_MAX = 300000UL;
static char mqttId[20];                       // pongklok_xxxxxx (Wemos) of pongcyd_xxxxxx (CYD)

// het voorvoegsel van alle MQTT-topics van deze klok (hangt af van de chip, verandert niet)
const char *mqtt_prefix() {
  static char p[20];
  snprintf(p, sizeof(p), MQTT_PREFIX_BASE "_%06x", (unsigned)plat_chip_id());
  return p;
}
// modus, helderheid, random, slaap, stijl, wekker, klaar, pongknipper, ntp laatste, ntp volgende, tijdzone, kloktijd,
// speciale dagen, speciale dagen tonen, icoontjes, slaapsoort, autodatum, random-interval
static int mqttSent[29] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
static const char *mqttEventResult = "-";     // antwoord op de laatste speciale dag uit Home Assistant
static bool mqttEventDone = false;

static const char *mqtt_topic(const char *suffix) {
  static char t[48];
  snprintf(t, sizeof(t), "%s/%s", mqttId, suffix);
  return t;
}

bool mqtt_connected() { return mqtt.connected(); }

static void mqtt_publish(const char *suffix, const char *value) { mqtt.publish(mqtt_topic(suffix), value, true); }

// een entiteit aanmelden bij Home Assistant; 'extra' zijn de velden die per soort verschillen
static void mqtt_announce_ram(const char *component, const char *object, const char *name, const char *extra) {
  static char topic[80];               // static: de stack van de ESP8266 is klein
  static char msg[760];
  snprintf(topic, sizeof(topic), "homeassistant/%s/%s/%s/config", component, mqttId, object);
  int n = snprintf(msg, sizeof(msg),
    "{\"name\":\"%s\",\"unique_id\":\"%s_%s\",\"availability_topic\":\"%s/status\",%s,"
    "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"%s\",\"model\":\"" BOARD_MODEL "\","
    "\"manufacturer\":\"Zelfbouw\",\"sw_version\":\"%s\",\"configuration_url\":\"http://%s\"}}",
    name, mqttId, object, mqttId, extra, mqttId, clock_name(), FW_VERSION, WiFi.localIP().toString().c_str());
  if (n <= 0 || n >= (int)sizeof(msg) || !mqtt.publish(topic, msg, true))
    Serial.printf("mqtt: aanmelden van %s mislukt\n", object);
}

// Namen uit flash (PSTR): eerst naar een kleine buffer kopiëren, dat spaart werkgeheugen
static void mqtt_announce_p(PGM_P component, PGM_P object, PGM_P name, const char *extra) {
  static char c[16], o[32], n[48];
  strncpy_P(c, component, sizeof(c) - 1); c[sizeof(c) - 1] = 0;
  strncpy_P(o, object, sizeof(o) - 1); o[sizeof(o) - 1] = 0;
  strncpy_P(n, name, sizeof(n) - 1); n[sizeof(n) - 1] = 0;
  mqtt_announce_ram(c, o, n, extra);
}
#define mqtt_announce(c, o, n, x) mqtt_announce_p(PSTR(c), PSTR(o), PSTR(n), (x))

static void mqtt_discovery() {
  static char x[360];
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/notify\"", mqttId);
  mqtt_announce("notify", "melding", "Melding", x);

  int n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/mode/set\",\"state_topic\":\"%s/mode\",\"options\":[", mqttId, mqttId);
  for (int i = 0; i <= NUM_DISPLAY_MODES && n < (int)sizeof(x); i++)
    n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", MODE_NAMES[i]);
  if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
  mqtt_announce("select", "modus", "Modus", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/brightness/set\",\"state_topic\":\"%s/brightness\",\"min\":0,\"max\":15,\"step\":1", mqttId, mqttId);
  mqtt_announce("number", "helderheid", "Helderheid", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/random/set\",\"state_topic\":\"%s/random\"", mqttId, mqttId);
  mqtt_announce("switch", "random", "Random", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/random_mins/set\",\"state_topic\":\"%s/random_mins\","
           "\"min\":1,\"max\":1440,\"step\":1,\"unit_of_measurement\":\"min\","
           "\"icon\":\"mdi:timer-refresh-outline\"", mqttId, mqttId);
  mqtt_announce("number", "random_interval", "Random-interval", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/random_mask/set\",\"state_topic\":\"%s/random_mask\","
           "\"icon\":\"mdi:dice-multiple\",\"max\":120", mqttId, mqttId);
  mqtt_announce("text", "random_modi", "Random-modi", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/sleep/set\",\"state_topic\":\"%s/sleep\"", mqttId, mqttId);
  mqtt_announce("switch", "slaapstand", "Slaapstand", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/pong_blink/set\",\"state_topic\":\"%s/pong_blink\"", mqttId, mqttId);
  mqtt_announce("switch", "pong_knipper", "Pong knipper op score", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/auto_date/set\",\"state_topic\":\"%s/auto_date\"", mqttId, mqttId);
  mqtt_announce("switch", "datum_auto", "Datum automatisch tonen", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/nieuwjaar/set\",\"state_topic\":\"%s/nieuwjaar\",\"icon\":\"mdi:firework\"", mqttId, mqttId);
  mqtt_announce("switch", "nieuwjaar", "Nieuwjaarsmelding", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/nieuwjaar_test/set\",\"icon\":\"mdi:firework\"", mqttId);
  mqtt_announce("button", "nieuwjaar_test", "Test nieuwjaarsmelding", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/weer_bron/set\",\"state_topic\":\"%s/weer_bron\",\"options\":[\"%s\",\"%s\"],\"icon\":\"mdi:weather-partly-cloudy\"", mqttId, mqttId, WX_SOURCE_NAMES[0], WX_SOURCE_NAMES[1]);
  mqtt_announce("select", "weer_bron", "Weerbron", x);

  n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/style/set\",\"state_topic\":\"%s/style\",\"options\":[", mqttId, mqttId);
  for (int i = 0; i < NOTIFY_STYLES && n < (int)sizeof(x); i++)
    n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", STYLE_NAMES[i]);
  if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
  mqtt_announce("select", "meldingstijl", "Meldingstijl", x);

  // tekstveld om op de apparaatpagina zelf een melding te typen
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/text/set\",\"state_topic\":\"%s/text\",\"max\":%d", mqttId, mqttId, MSG_MAX);
  mqtt_announce("text", "meldingtekst", "Meldingtekst", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/timer/set\",\"state_topic\":\"%s/timer\",\"min\":0,\"max\":%d,"
           "\"step\":1,\"unit_of_measurement\":\"min\",\"icon\":\"mdi:timer-outline\"", mqttId, mqttId, TIMER_MAX_MIN);
  mqtt_announce("number", "wekker", "Timer", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/timer_done\",\"icon\":\"mdi:bell-ring\"", mqttId);
  mqtt_announce("binary_sensor", "wekker_klaar", "Timer klaar", x);

  // voor een timer die ergens anders loopt (bijv. Alexa): resterende tijd in seconden
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/timer_seconds/set\",\"min\":0,\"max\":%ld,\"step\":1,\"mode\":\"box\","
           "\"unit_of_measurement\":\"s\",\"icon\":\"mdi:timer-sync-outline\"", mqttId, TIMER_MAX_MIN * 60L);
  mqtt_announce("number", "timer_seconden", "Timer seconden", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/ntp_last\",\"device_class\":\"timestamp\",\"entity_category\":\"diagnostic\"", mqttId);
  mqtt_announce("sensor", "ntp_laatste", "NTP laatste sync", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/ntp_next\",\"device_class\":\"timestamp\",\"entity_category\":\"diagnostic\"", mqttId);
  mqtt_announce("sensor", "ntp_volgende", "NTP volgende sync", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/clock_time\",\"icon\":\"mdi:clock-outline\"", mqttId);
  mqtt_announce("sensor", "kloktijd", "Kloktijd", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/timezone\",\"icon\":\"mdi:map-clock\",\"entity_category\":\"diagnostic\"", mqttId);
  mqtt_announce("sensor", "tijdzone", "Tijdzone", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/prefix\",\"icon\":\"mdi:identifier\",\"entity_category\":\"diagnostic\"", mqttId);
  mqtt_announce("sensor", "mqtt_voorvoegsel", "MQTT-voorvoegsel", x);

  // firmwareversie als gewone sensor (niet diagnostisch), zodat hij op een dashboard kan
  snprintf(x, sizeof(x), "\"state_topic\":\"%s/firmware\",\"icon\":\"mdi:chip\"", mqttId);
  mqtt_announce("sensor", "firmware", "Firmware", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/ntp_sync/set\",\"icon\":\"mdi:sync\"", mqttId);
  mqtt_announce("button", "ntp_sync", "NTP sync", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/restart/set\",\"device_class\":\"restart\",\"entity_category\":\"config\"", mqttId);
  mqtt_announce("button", "herstart", "Klok herstarten", x);

  // speciale dagen: invoerveld, antwoord daarop en de hele lijst
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/event/set\",\"state_topic\":\"%s/event_input\",\"max\":60,"
           "\"icon\":\"mdi:calendar-edit\"", mqttId, mqttId);
  mqtt_announce("text", "speciale_dag", "Speciale dag invoeren", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/event_result\",\"icon\":\"mdi:calendar-check\"", mqttId);
  mqtt_announce("sensor", "speciale_dag_antwoord", "Speciale dag antwoord", x);

  snprintf(x, sizeof(x), "\"state_topic\":\"%s/events\",\"json_attributes_topic\":\"%s/events_list\","
           "\"icon\":\"mdi:calendar-star\"", mqttId, mqttId);
  mqtt_announce("sensor", "speciale_dagen", "Speciale dagen", x);

  n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/events_every/set\",\"state_topic\":\"%s/events_every\","
               "\"icon\":\"mdi:calendar-clock\",\"options\":[", mqttId, mqttId);
  for (int i = 0; i < EVERY_CHOICES && n < (int)sizeof(x); i++)
    n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", EVERY_NAMES[i]);
  if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
  mqtt_announce("select", "speciale_dagen_tonen", "Speciale dagen tonen", x);

  n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/sleep_kind/set\",\"state_topic\":\"%s/sleep_kind\","
               "\"icon\":\"mdi:power-sleep\",\"options\":[", mqttId, mqttId);
  for (int i = 0; i < SLEEP_KINDS && n < (int)sizeof(x); i++)
    n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", SLEEP_KIND_NAMES[i]);
  if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
  mqtt_announce("select", "slaapstand_soort", "Slaapstand soort", x);

  n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/icons_move/set\",\"state_topic\":\"%s/icons_move\","
               "\"icon\":\"mdi:animation-play\",\"options\":[", mqttId, mqttId);
  for (int i = 0; i < ICON_MOVE_CHOICES && n < (int)sizeof(x); i++)
    n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", ICON_MOVE_NAMES[ICON_MOVE_ORDER[i]]);
  if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
  mqtt_announce("select", "icoontjes_bewegen", "Icoontjes bewegen", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/mqtt_style/set\",\"state_topic\":\"%s/mqtt_style\","
           "\"icon\":\"mdi:text-box-outline\",\"options\":[\"%s\",\"%s\"]", mqttId, mqttId, KV_STYLE_NAMES[0], KV_STYLE_NAMES[1]);
  mqtt_announce("select", "mqtt_weergave", "MQTT weergave", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/mqtt_speed/set\",\"state_topic\":\"%s/mqtt_speed\","
           "\"icon\":\"mdi:speedometer\",\"min\":3,\"max\":30,\"step\":1,\"unit_of_measurement\":\"px/s\"", mqttId, mqttId);
  mqtt_announce("number", "mqtt_scrolsnelheid", "MQTT scrolsnelheid", x);

  for (int i = 1; i <= 4; i++) {
    char oid[16], nm[24];
    snprintf(oid, sizeof(oid), "mqtt_waarde%d", i);
    snprintf(nm, sizeof(nm), "MQTT waarde %d", i);
    snprintf(x, sizeof(x), "\"command_topic\":\"%s/mqtt_aan%d/set\",\"state_topic\":\"%s/mqtt_aan%d\",\"icon\":\"mdi:numeric-%d-box-outline\"", mqttId, i, mqttId, i, i);
    mqtt_announce_ram("switch", oid, nm, x);
  }
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/mqtt_interval/set\",\"state_topic\":\"%s/mqtt_interval\","
           "\"icon\":\"mdi:timer-sand\",\"min\":2,\"max\":255,\"step\":1,\"unit_of_measurement\":\"s\"", mqttId, mqttId);
  mqtt_announce("number", "mqtt_wisselinterval", "MQTT wisselinterval", x);
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/mqtt_random/set\",\"state_topic\":\"%s/mqtt_random\",\"icon\":\"mdi:shuffle-variant\"", mqttId, mqttId);
  mqtt_announce("switch", "mqtt_willekeurig", "MQTT willekeurige volgorde", x);

  snprintf(x, sizeof(x), "\"command_topic\":\"%s/date/set\"", mqttId);
  mqtt_announce("button", "datum", "Toon datum", x);

#if BOARD_CYD
  // aanraken: per gebaar een actie (topics touch0..touch3)
  static const char *const tObj[TOUCH_GESTURES] = { "aanraken_tik_links", "aanraken_tik_rechts", "aanraken_dubbele_tik", "aanraken_vasthouden" };
  static const char *const tIcon[TOUCH_GESTURES] = { "gesture-tap", "gesture-tap", "gesture-double-tap", "gesture-tap-hold" };
  for (byte g = 0; g < TOUCH_GESTURES; g++) {
    char nm[32];
    snprintf(nm, sizeof(nm), "Aanraken %s", TOUCH_GESTURE_NAMES[g]);
    nm[9] = tolower(nm[9]);                      // "Aanraken tik links"
    n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/touch%d/set\",\"state_topic\":\"%s/touch%d\","
                 "\"icon\":\"mdi:%s\",\"entity_category\":\"config\",\"options\":[", mqttId, g, mqttId, g, tIcon[g]);
    for (int i = 0; i < TACT_COUNT && n < (int)sizeof(x); i++)
      n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", TOUCH_ACT_NAMES[i]);
    if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
    mqtt_announce_ram("select", tObj[g], nm, x);
  }
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/touch_cal/set\",\"icon\":\"mdi:target\",\"entity_category\":\"config\"", mqttId);
  mqtt_announce("button", "aanraken_kalibreren", "Aanraken kalibreren", x);
  // v15.95: tekst boven de klok (de Wemos heeft geen plek voor zo'n tekst)
  snprintf(x, sizeof(x), "\"command_topic\":\"%s/title/set\",\"state_topic\":\"%s/title\","
           "\"icon\":\"mdi:format-title\",\"min\":0,\"max\":%d", mqttId, mqttId, TITLE_MAX);
  mqtt_announce("text", "tekst_boven_klok", "Tekst boven de klok", x);
#endif
#if BOARD_TDECK
  // v15.97: toetsenbordverlichting (alleen T-Deck)
  n = snprintf(x, sizeof(x), "\"command_topic\":\"%s/kblight/set\",\"state_topic\":\"%s/kblight\","
               "\"icon\":\"mdi:keyboard-outline\",\"options\":[", mqttId, mqttId);
  for (int i = 0; i < KB_LIGHT_COUNT && n < (int)sizeof(x); i++)
    n += snprintf(x + n, sizeof(x) - n, "%s\"%s\"", i ? "," : "", KB_LIGHT_NAMES[i]);
  if (n < (int)sizeof(x)) snprintf(x + n, sizeof(x) - n, "]");
  mqtt_announce_ram("select", "toetsenbordverlichting", "Toetsenbordverlichting", x);
#endif
}

// tijdstip voor Home Assistant (UTC); "None" = onbekend
static void mqtt_publish_time(const char *suffix, time_t t) {
  char v[28] = "None";
  if (t) {
    struct tm u;
    gmtime_r(&t, &u);
    snprintf(v, sizeof(v), "%04d-%02d-%02dT%02d:%02d:%02d+00:00", u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec);
  }
  mqtt_publish(suffix, v);
}

// de ingestelde tijdzone, met de naam uit de keuzelijst
static void mqtt_publish_zone() {
  static char v[100];
  bool autoDst;
  int zone = tz_find(cfg.tz, &autoDst);
  if (zone < 0) snprintf(v, sizeof(v), "Eigen instelling: %s", cfg.tz);
  else {
    TimeZoneChoice z = tz_get(zone);
    snprintf(v, sizeof(v), "%s%s", z.label, autoDst ? "" : " - zonder zomertijd");
  }
  mqtt_publish("timezone", v);
  mqtt_publish("prefix", mqttId);
  mqtt_publish("firmware", FW_VERSION);
}

// datum en tijd zoals de klok ze toont
static void mqtt_publish_clock() {
  char v[20] = "None";
  if (time_valid()) {
    time_t t = time(nullptr);
    struct tm lt;
    localtime_r(&t, &lt);
    snprintf(v, sizeof(v), "%02d-%02d-%04d %02d:%02d", lt.tm_mday, lt.tm_mon + 1, lt.tm_year + 1900, lt.tm_hour, lt.tm_min);
  }
  mqtt_publish("clock_time", v);
}

// een regel voor de lijst, als JSON-tekst: "30-11 tekst"
static size_t event_json(const Event &e, bool first, char *out, size_t size) {
  size_t n = snprintf(out, size, "%s\"%02d-%02d ", first ? "" : ",", e.day, e.month);
  for (int i = 0; i < EVENT_TEXT && e.text[i] && n + 4 < size; i++) {
    char c = e.text[i];
    if (c == '"' || c == '\\') out[n++] = '\\';
    out[n++] = (uint8_t)c < ' ' ? ' ' : c;
  }
  out[n++] = '"';
  out[n] = 0;
  return n;
}

// aantal speciale dagen en de lijst zelf; de lijst gaat in stukjes, zo is er geen grote buffer nodig
static void mqtt_publish_events() {
  static char line[EVENT_TEXT * 2 + 16];
  int count = 0;
  size_t len = 0;
  for (int i = 0; i < EVENT_COUNT; i++)
    if (ex.events[i].text[0]) len += event_json(ex.events[i], !count++, line, sizeof(line));
  if (!mqtt.beginPublish(mqtt_topic("events_list"), len + 12, true)) return;
  mqtt.write((const uint8_t *)"{\"dagen\":[", 10);
  int k = 0;
  for (int i = 0; i < EVENT_COUNT; i++)
    if (ex.events[i].text[0]) {
      size_t n = event_json(ex.events[i], !k++, line, sizeof(line));
      mqtt.write((const uint8_t *)line, n);
    }
  mqtt.write((const uint8_t *)"]}", 2);
  mqtt.endPublish();
  snprintf(line, sizeof(line), "%d", count);
  mqtt_publish("events", line);
}

static void mqtt_publish_states(bool force) {
  int now[29] = { clock_mode <= NUM_DISPLAY_MODES ? clock_mode : mqttSent[0], brightness, random_mode, ex.sleepOn,
                 ex.notifyStyle, (int)((timer_remaining() + 59) / 60), alarmOn, ex.pongBlink,
                  (int)ntp_last_time(), (int)ntp_next_time(),
                  (int)(fnv(cfg.tz, strlen(cfg.tz)) & 0x7FFFFFFF), time_valid() ? (int)(time(nullptr) / 60) : 0,
                  (int)(fnv((const char *)ex.events, sizeof(ex.events)) & 0x7FFFFFFF),
                  ex.eventsEvery, ex.iconStill, ex.sleepDim, ex.autoDate, (int)ex.randomMins, (int)(rmask_get() & RANDOM_MASK_ALL), vb.style, vb.speed,
                  (vb.flags & 1) != 0, (vb.flags & 2) != 0, (vb.flags & 4) != 0, (vb.flags & 8) != 0, vb.every, (vb.flags & VB_RANDOM) != 0, !ex.nyOff, wx.source };
  char v[8];
  for (int i = 0; i < 29; i++) {
    if (now[i] < 0 || (!force && now[i] == mqttSent[i])) continue;
    mqttSent[i] = now[i];
    if (i == 0) mqtt_publish("mode", MODE_NAMES[now[0]]);
    else if (i == 1) { snprintf(v, sizeof(v), "%d", now[1]); mqtt_publish("brightness", v); }
    else if (i == 4) mqtt_publish("style", STYLE_NAMES[now[4]]);
    else if (i == 5) { snprintf(v, sizeof(v), "%d", now[5]); mqtt_publish("timer", v); }
    else if (i == 6) mqtt_publish("timer_done", now[6] ? "ON" : "OFF");
    else if (i == 7) mqtt_publish("pong_blink", now[7] ? "ON" : "OFF");
    else if (i == 8) mqtt_publish_time("ntp_last", now[8]);
    else if (i == 9) mqtt_publish_time("ntp_next", now[9]);
    else if (i == 10) { mqtt_publish_zone(); mqttSent[11] = -1; }     // andere zone: ook de kloktijd opnieuw
    else if (i == 11) mqtt_publish_clock();
    else if (i == 12) mqtt_publish_events();
    else if (i == 13) {
      const char *name = "None";           // andere waarde (uit een back-up): onbekend
      for (int k = 0; k < EVERY_CHOICES; k++) if (EVERY_MIN[k] == now[13]) name = EVERY_NAMES[k];
      mqtt_publish("events_every", name);
    }
    else if (i == 14) mqtt_publish("icons_move", ICON_MOVE_NAMES[now[14]]);
    else if (i == 15 && now[15] < SLEEP_KINDS) mqtt_publish("sleep_kind", SLEEP_KIND_NAMES[now[15]]);
    else if (i == 16) mqtt_publish("auto_date", now[16] ? "ON" : "OFF");
    else if (i == 17) { snprintf(v, sizeof(v), "%d", now[17]); mqtt_publish("random_mins", v); }
    else if (i == 18) {
      // komma-gescheiden modussenamen
      char list[120];
      int pos = 0;
      list[0] = 0;
      for (int k = 0; k <= NUM_DISPLAY_MODES; k++) {
        if (!(now[18] & (1 << k))) continue;
        if (pos && pos < (int)sizeof(list) - 1) list[pos++] = ',';
        const char *nm = MODE_NAMES[k];
        while (*nm && pos < (int)sizeof(list) - 1) list[pos++] = *nm++;
      }
      list[pos] = 0;
      mqtt_publish("random_mask", list);
    }
    else if (i == 19) mqtt_publish("mqtt_style", KV_STYLE_NAMES[now[19] ? 1 : 0]);
    else if (i == 20) { snprintf(v, sizeof(v), "%d", now[20]); mqtt_publish("mqtt_speed", v); }
    else if (i >= 21 && i <= 24) { char t[16]; snprintf(t, sizeof(t), "mqtt_aan%d", i - 20); mqtt_publish(t, now[i] ? "ON" : "OFF"); }
    else if (i == 25) { snprintf(v, sizeof(v), "%d", now[25]); mqtt_publish("mqtt_interval", v); }
    else if (i == 26) mqtt_publish("mqtt_random", now[26] ? "ON" : "OFF");
    else if (i == 27) mqtt_publish("nieuwjaar", now[27] ? "ON" : "OFF");
    else if (i == 28) mqtt_publish("weer_bron", WX_SOURCE_NAMES[now[28] ? 1 : 0]);
    else mqtt_publish(i == 2 ? "random" : "sleep", now[i] ? "ON" : "OFF");
  }
#if BOARD_CYD
  static int touchSent[TOUCH_GESTURES] = { -1, -1, -1, -1 };
  for (byte g = 0; g < TOUCH_GESTURES; g++) {
    int a = touch_act(g);
    if (!force && a == touchSent[g]) continue;
    touchSent[g] = a;
    char t[8];
    snprintf(t, sizeof(t), "touch%d", g);
    mqtt_publish(t, TOUCH_ACT_NAMES[a]);
  }
  static char titleSent[TITLE_MAX + 1];
  static bool titleKnown = false;
  if (force || !titleKnown || strcmp(titleSent, cy.title)) {
    strlcpy(titleSent, cy.title, sizeof(titleSent));
    titleKnown = true;
    mqtt_publish("title", cy.title);
  }
#endif
#if BOARD_TDECK
  static int kbSent = -1;
  if (force || kbSent != kb_light()) {
    kbSent = kb_light();
    mqtt_publish("kblight", KB_LIGHT_NAMES[kbSent]);
  }
#endif
}

static unsigned long mqttConnectedAt = 0;
static bool mqttAnnounce = false;      // aanmelden gebeurt buiten de callback (die deelt de buffer)
static bool mqttClearText = false;     // tekstveld weer leegmaken, zodat dezelfde tekst nog eens kan

static char kvSub[4][64];               // topics van de MQTT-modus waarop nu geluisterd wordt
static char wxSub[2][64];               // topics van de Weer-modus (temperatuur, toestand)

// luisteren op de topics van de MQTT-modus (na verbinden en na wijzigen op de webpagina)
void mqtt_value_subscribe() {
  if (!mqtt.connected()) return;
  for (int i = 0; i < 4; i++) {
    if (kvSub[i][0] && strcmp(kvSub[i], vb.s[i].topic)) mqtt.unsubscribe(kvSub[i]);
    if (vb.s[i].topic[0] && strcmp(kvSub[i], vb.s[i].topic)) mqtt.subscribe(vb.s[i].topic);
    strlcpy(kvSub[i], vb.s[i].topic, sizeof(kvSub[i]));
  }
}

// luisteren op de topics van de Weer-modus (alleen als de bron Home Assistant is)
void mqtt_wx_subscribe() {
  if (!mqtt.connected()) return;
  const char *want[2] = { wx.source == 0 ? wx.tempTopic : "", wx.source == 0 ? wx.condTopic : "" };
  for (int i = 0; i < 2; i++) {
    if (wxSub[i][0] && strcmp(wxSub[i], want[i])) mqtt.unsubscribe(wxSub[i]);
    if (want[i][0] && strcmp(wxSub[i], want[i])) mqtt.subscribe(want[i]);
    strlcpy(wxSub[i], want[i], sizeof(wxSub[i]));
  }
}

static void mqtt_message(char *topic, byte *payload, unsigned int len) {
  static char v[MSG_MAX * 3 + 1];      // ruimte voor UTF-8
  unsigned int n = len < sizeof(v) - 1 ? len : sizeof(v) - 1;
  if (n) memcpy(v, payload, n);
  v[n] = 0;

  if (!strcmp(topic, "homeassistant/status")) {
    if (!strcmp(v, "online")) mqttAnnounce = true;      // Home Assistant is herstart
    return;
  }
  if (wx.source == 0 && wx.tempTopic[0] && !strcmp(topic, wx.tempTopic)) { wx_incoming_temp(v); return; }
  if (wx.source == 0 && wx.condTopic[0] && !strcmp(topic, wx.condTopic)) { wx_incoming_cond(v); return; }
  for (int i = 0; i < 4; i++)
    if (vb.s[i].topic[0] && !strcmp(topic, vb.s[i].topic)) { mqtt_value_incoming(i, v); return; }
  size_t idLen = strlen(mqttId);
  if (strncmp(topic, mqttId, idLen) || topic[idLen] != '/') return;
  const char *what = topic + idLen + 1;
  Serial.printf("mqtt: %s = %s\n", what, v);

  if (!strcmp(what, "notify")) request_notification(v);
  else if (!strncmp(what, "waarde", 6) && what[6] >= '1' && what[6] <= '4' && !strcmp(what + 7, "/set"))
    mqtt_value_set(what[6] - '1', v);
  else if (!strcmp(what, "text/set")) { request_notification(v); mqttClearText = true; }
  else if (!strcmp(what, "style/set")) {
    for (int i = 0; i < NOTIFY_STYLES; i++)
      if (!strcmp(v, STYLE_NAMES[i])) apply_notify_style(i);
  }
  else if (!strcmp(what, "mode/set")) {
    for (int i = 0; i <= NUM_DISPLAY_MODES; i++)
      if (!strcmp(v, MODE_NAMES[i])) request_mode(i);
  }
  else if (!strcmp(what, "brightness/set")) {
    long b = parse_int(v, 0, 15, -1);
    if (b >= 0) apply_brightness(b);
  }
  else if (!strcmp(what, "random/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) apply_random(v[1] == 'N');
  else if (!strcmp(what, "sleep/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) apply_sleep(v[1] == 'N');
  else if (!strcmp(what, "pong_blink/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) apply_pong_blink(v[1] == 'N');
  else if (!strcmp(what, "auto_date/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) apply_auto_date(v[1] == 'N');
  else if (!strcmp(what, "random_mins/set")) {
    long m = parse_int(v, 1, 1440, -1);
    if (m >= 0) apply_random_mins(m);
  }
  else if (!strcmp(what, "random_mask/set")) {
    // komma- of spatie-gescheiden modussenamen; leeg = alles
    uint32_t mask = 0;
    char buf[128];
    strlcpy(buf, v, sizeof(buf));
    char *save = nullptr;
    for (char *tok = strtok_r(buf, ",;", &save); tok; tok = strtok_r(nullptr, ",;", &save)) {
      while (*tok == ' ') tok++;
      char *end = tok + strlen(tok);
      while (end > tok && end[-1] == ' ') *--end = 0;
      if (!*tok) continue;
      for (int i = 0; i <= NUM_DISPLAY_MODES; i++)
        if (!strcmp(tok, MODE_NAMES[i])) mask |= (1UL << i);
    }
    apply_random_mask(mask);
  }
  else if (!strcmp(what, "event/set")) {
    if (v[0]) { mqttEventResult = event_command(v); mqttEventDone = true; }
  }
  else if (!strcmp(what, "events_every/set")) {
    for (int i = 0; i < EVERY_CHOICES; i++)
      if (!strcmp(v, EVERY_NAMES[i])) apply_events_every(EVERY_MIN[i]);
  }
  else if (!strcmp(what, "sleep_kind/set")) {
    for (int i = 0; i < SLEEP_KINDS; i++)
      if (!strcmp(v, SLEEP_KIND_NAMES[i])) apply_sleep_kind(i);
  }
  else if (!strcmp(what, "icons_move/set")) {
    for (int i = 0; i < ICON_MOVE_CHOICES; i++)
      if (!strcmp(v, ICON_MOVE_NAMES[i])) apply_icon_move(i);
  }
  else if (!strcmp(what, "mqtt_style/set")) {
    for (int i = 0; i < 2; i++)
      if (!strcmp(v, KV_STYLE_NAMES[i]) && vb.style != i) { vb.style = i; settings_save(); }
  }
  else if (!strcmp(what, "mqtt_speed/set")) {
    long sp = parse_int(v, 3, 30, -1);
    if (sp > 0 && vb.speed != sp) { vb.speed = sp; settings_save(); }
  }
  else if (!strncmp(what, "mqtt_aan", 8) && what[8] >= '1' && what[8] <= '4' && !strcmp(what + 9, "/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) {
    byte bit = VB_ON(what[8] - '1');
    byte f = v[1] == 'N' ? (vb.flags | bit) : (vb.flags & ~bit);
    if (f != vb.flags) { vb.flags = f; settings_save(); }
  }
  else if (!strcmp(what, "mqtt_random/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) {
    byte f = v[1] == 'N' ? (vb.flags | VB_RANDOM) : (vb.flags & ~VB_RANDOM);
    if (f != vb.flags) { vb.flags = f; settings_save(); }
  }
  else if (!strcmp(what, "mqtt_interval/set")) {
    long sp = parse_int(v, 2, 255, -1);
    if (sp > 0 && vb.every != sp) { vb.every = sp; settings_save(); }
  }
  else if (!strcmp(what, "date/set")) request_date();
  else if (!strcmp(what, "nieuwjaar/set") && (!strcmp(v, "ON") || !strcmp(v, "OFF"))) apply_ny(v[1] == 'N');
  else if (!strcmp(what, "nieuwjaar_test/set")) request_ny_test();
  else if (!strcmp(what, "weer_bron/set")) {
    for (int i = 0; i < 2; i++)
      if (!strcmp(v, WX_SOURCE_NAMES[i])) apply_wx_source(i);
  }
#if BOARD_CYD
  else if (!strcmp(what, "title/set")) apply_title(v);
#if BOARD_TDECK
  else if (!strcmp(what, "kblight/set")) {
    for (int i = 0; i < KB_LIGHT_COUNT; i++)
      if (!strcmp(v, KB_LIGHT_NAMES[i])) apply_kb_light(i);
  }
#endif
  else if (!strcmp(what, "touch_cal/set")) {
    if (millis() - mqttConnectedAt > MQTT_RESTART_GUARD_MS) touch_cal_request();   // niet door een bewaard bericht
  }
  else if (!strncmp(what, "touch", 5) && what[5] >= '0' && what[5] < '0' + TOUCH_GESTURES && !strcmp(what + 6, "/set")) {
    for (int i = 0; i < TACT_COUNT; i++)
      if (!strcmp(v, TOUCH_ACT_NAMES[i])) apply_touch_act(what[5] - '0', i);
  }
#endif
  else if (!strcmp(what, "ntp_sync/set")) ntp_sync_request();
  else if (!strcmp(what, "restart/set")) {
    // vlak na het verbinden niet: een bewaard (retained) bericht zou de klok steeds opnieuw laten herstarten
    if (!strcmp(v, "PRESS") && millis() - mqttConnectedAt > MQTT_RESTART_GUARD_MS) request_restart();
  }
  else if (!strcmp(what, "timer/set")) {
    long m = parse_int(v, 0, TIMER_MAX_MIN, -1);
    if (m >= 0) { request_timer(m * 60); mqttSent[5] = -1; }
  }
  else if (!strcmp(what, "timer_seconds/set")) {
    long s = parse_int(v, 0, TIMER_MAX_MIN * 60L, -1);
    if (s >= 0) request_timer_sync(s);
  }
}

void mqtt_stop() {
  if (mqtt.connected()) {
    mqtt_publish("status", "offline");
    mqtt.disconnect();
  }
}

// na het wijzigen van de MQTT-instellingen
void mqtt_reconfigure() {
  mqtt_stop();
  mqttPause = 0;                       // meteen opnieuw verbinden
}

static void mqtt_connect() {
  strlcpy(mqttId, mqtt_prefix(), sizeof(mqttId));
  IPAddress ip;
#if BOARD_CYD
  bool ok = WiFi.hostByName(ex.mqttHost, ip) == 1;
#else
  bool ok = WiFi.hostByName(ex.mqttHost, ip, 1000) == 1;
#endif
  if (ok) {
#if BOARD_CYD
    mqttSock.setTimeout(2);                   // ESP32 (core 2.x): in seconden, 1500 was 25 minuten
#else
    mqttSock.setTimeout(1500);                // korte time-out: de klok mag niet blijven hangen
#endif
    mqtt.setServer(ip, ex.mqttPort);
    mqtt.setSocketTimeout(2);
    mqtt.setKeepAlive(60);
    mqtt.setBufferSize(1024);
    mqtt.setCallback(mqtt_message);
    char will[48];
    strlcpy(will, mqtt_topic("status"), sizeof(will));
    ok = mqtt.connect(mqttId, ex.mqttUser[0] ? ex.mqttUser : nullptr, ex.mqttUser[0] ? ex.mqttPass : nullptr,
                      will, 0, true, "offline");
  }
  if (ok) {
    Serial.println(F("mqtt: verbonden"));
    mqttConnectedAt = millis();
    mqttPause = 0;
    mqtt_publish("status", "online");
    mqtt.subscribe(mqtt_topic("notify"));
    static const char *const subs[] = { "mode/set", "brightness/set", "random/set", "sleep/set", "date/set",
                                        "style/set", "text/set", "timer/set", "timer_seconds/set",
                                        "pong_blink/set", "auto_date/set", "random_mins/set", "random_mask/set", "ntp_sync/set", "restart/set", "event/set",
                                        "events_every/set",
                                        "icons_move/set",
                                        "sleep_kind/set", "mqtt_style/set", "mqtt_speed/set", "mqtt_aan1/set", "mqtt_aan2/set", "mqtt_aan3/set", "mqtt_aan4/set", "mqtt_interval/set", "mqtt_random/set", "nieuwjaar/set", "nieuwjaar_test/set", "weer_bron/set",
                                        "waarde1/set", "waarde2/set", "waarde3/set", "waarde4/set" };
    for (unsigned i = 0; i < sizeof(subs) / sizeof(subs[0]); i++) mqtt.subscribe(mqtt_topic(subs[i]));
#if BOARD_CYD
    for (int g = 0; g < TOUCH_GESTURES; g++) { char t[12]; snprintf(t, sizeof(t), "touch%d/set", g); mqtt.subscribe(mqtt_topic(t)); }
    mqtt.subscribe(mqtt_topic("touch_cal/set"));
    mqtt.subscribe(mqtt_topic("title/set"));
#if BOARD_TDECK
    mqtt.subscribe(mqtt_topic("kblight/set"));
#endif
#endif
    mqtt.subscribe("homeassistant/status");
    memset(kvSub, 0, sizeof(kvSub));
    mqtt_value_subscribe();
    memset(wxSub, 0, sizeof(wxSub));
    mqtt_wx_subscribe();
    mqttAnnounce = true;
  } else {
    mqttPause = mqttPause ? min(mqttPause * 2, MQTT_PAUSE_MAX) : MQTT_PAUSE_MIN;
    Serial.printf("mqtt: geen verbinding (status %d), nieuwe poging over %lu s\n", mqtt.state(), mqttPause / 1000);
  }
}

void mqtt_service() {
  if (!ex.mqttHost[0]) return;
  if (!mqtt.connected()) {
    if (millis() - mqttLastTry < mqttPause) return;
    mqtt_connect();
    mqttLastTry = millis();
    return;
  }
  mqtt.loop();
  if (mqttAnnounce) {
    mqttAnnounce = false;
    mqtt_discovery();
    mqtt_publish("status", "online");
    mqtt_publish_states(true);
    mqtt_publish("event_result", mqttEventResult);
    mqttClearText = true;
    mqttEventDone = false;
    mqtt.publish(mqtt_topic("event_input"), "", false);
  } else {
    mqtt_publish_states(false);
  }
  if (mqttClearText && mqtt.connected()) {
    mqttClearText = false;
    mqtt.publish(mqtt_topic("text"), "", false);    // niet bewaard: een lege bewaarde boodschap wist alleen
  }
  if (mqttEventDone && mqtt.connected()) {
    mqttEventDone = false;
    mqtt_publish("event_result", mqttEventResult);
    mqtt.publish(mqtt_topic("event_input"), "", false);   // invoerveld weer leeg
  }
}
