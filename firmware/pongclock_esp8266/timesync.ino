// Tijd: NTP via WiFi, met optionele DS3231 als reserve (I2C, adres 0x68, bewaart UTC)

static void show_text(const char *a, const char *b);

static const uint8_t RTC_ADDR = 0x68;
static bool rtcPresent = false;
static volatile bool rtcDirty = false;   // true na een NTP-sync of handmatig instellen

static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

static bool rtc_read_utc(time_t &out) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((int)RTC_ADDR, 7) != 7) return false;
  uint8_t sec = bcd2dec(Wire.read() & 0x7F);
  uint8_t min = bcd2dec(Wire.read());
  uint8_t hr  = bcd2dec(Wire.read() & 0x3F);
  Wire.read();                                  // weekday, not used
  uint8_t day = bcd2dec(Wire.read());
  uint8_t mon = bcd2dec(Wire.read() & 0x1F);
  uint16_t yr = 2000 + bcd2dec(Wire.read());
  if (yr < 2024 || mon < 1 || mon > 12 || day < 1 || day > 31) return false;  // oscillator stopped / battery empty
  struct tm t = {};
  t.tm_sec = sec; t.tm_min = min; t.tm_hour = hr;
  t.tm_mday = day; t.tm_mon = mon - 1; t.tm_year = yr - 1900;
  // Interpret as UTC regardless of the active TZ
  char *old = getenv("TZ");
  String saved = old ? String(old) : String("");
  setenv("TZ", "UTC0", 1); tzset();
  out = mktime(&t);
  setenv("TZ", saved.c_str(), 1); tzset();
  return true;
}

static void rtc_write_utc(time_t utc) {
  struct tm t;
  gmtime_r(&utc, &t);
  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0);
  Wire.write(dec2bcd(t.tm_sec));
  Wire.write(dec2bcd(t.tm_min));
  Wire.write(dec2bcd(t.tm_hour));
  Wire.write(dec2bcd(t.tm_wday + 1));
  Wire.write(dec2bcd(t.tm_mday));
  Wire.write(dec2bcd(t.tm_mon + 1));
  Wire.write(dec2bcd(t.tm_year - 100));
  Wire.endTransmission();
}

static bool ntpSeen = false;             // ooit een NTP-tijd ontvangen
static unsigned long ntpLast = 0;        // moment van de laatste NTP-tijd
static time_t ntpLastTime = 0;           // datum en tijd van de laatste NTP-tijd
static unsigned long ntpRetry = 0;
static bool ntpPending = false;          // gevraagd, nog geen antwoord
static unsigned long ntpAsked = 0;       // moment van de laatste vraag
static unsigned long rtcLastRead = 0;

// Aangeroepen door de core als de systeemtijd gezet is. Alleen een NTP-tijd gaat terug naar de RTC.
static void on_time_set(bool fromSntp) {
  if (fromSntp) { rtcDirty = true; ntpSeen = true; ntpLast = millis(); ntpLastTime = time(nullptr); ntpPending = false; }
}

bool ntp_fresh() { return ntpSeen && millis() - ntpLast < NTP_STALE_MS; }
bool time_valid() { return time(nullptr) > 1700000000; }
bool rtc_available() { return rtcPresent; }

// Actuele tijd uit de RTC lezen, voor de webpagina. false = geen RTC of ongeldige tijd (batterij leeg / nooit gezet).
bool rtc_now(time_t &out) { return rtcPresent && rtc_read_utc(out); }

// Hoe vaak SNTP de tijd ophaalt (vervangt de standaardfunctie van de ESP8266-core).
#if BOARD_CYD
static void on_sntp_sync(struct timeval *tv) { on_time_set(true); }   // ESP32: alleen bij een echte NTP-tijd
#else
uint32_t sntp_update_delay_MS_rfc_not_less_than_15000() { return NTP_INTERVAL_MS; }
#endif

time_t ntp_last_time() { return ntpLastTime; }     // 0 = nog niet gelukt sinds het opstarten

// Verwachte volgende keer. 0 = onbekend: er is geen WiFi, of de tijd is te laat en wordt opnieuw geprobeerd.
time_t ntp_next_time() {
  if (!ntpSeen || WiFi.status() != WL_CONNECTED) return 0;
  if (millis() - ntpLast > NTP_INTERVAL_MS + 60000UL) return 0;
  if (ntpPending && millis() - ntpAsked > 60000UL) return 0;
  return ntpLastTime + NTP_INTERVAL_MS / 1000UL;
}

// Tijd uit de RTC overnemen. Kleine verschillen (< 2 s) negeren, de RTC telt in hele seconden.
static void rtc_apply() {
  time_t t;
  rtcLastRead = millis();
  if (!rtcPresent || !rtc_read_utc(t)) return;
  long diff = (long)(t - time(nullptr));
  if (diff > -2 && diff < 2) return;
  struct timeval tv = { t, 0 };
  settimeofday(&tv, nullptr);
  Serial.printf("tijd uit RTC overgenomen (verschil %ld s)\n", diff);
}

// tijdzone en NTP-server uit de instellingen toepassen (herstart ook SNTP)
void time_apply_settings() {
  ntpPending = true;
  ntpAsked = millis();
#if BOARD_CYD
  sntp_set_sync_interval(NTP_INTERVAL_MS);
  configTzTime(cfg.tz, cfg.ntp, NTP_SERVER_2);
#else
  configTime(cfg.tz, cfg.ntp, NTP_SERVER_2);
#endif
}

// Knop "NTP sync". 0 = gevraagd, 1 = geen WiFi, 2 = net al gevraagd.
int ntp_sync_request() {
  if (WiFi.status() != WL_CONNECTED) return 1;
  if (millis() - ntpAsked < NTP_MIN_GAP_MS) return 2;
  time_apply_settings();                 // herstart SNTP: die vraagt meteen de tijd op
  Serial.println(F("NTP sync gevraagd"));
  return 0;
}

// Aangeroepen vanuit get_time(). SNTP ververst zelf elk uur; blijft dat uit, dan volgen we de RTC
// en proberen we elke paar minuten opnieuw.
void time_service() {
  if (rtcDirty) {
    rtcDirty = false;
    if (rtcPresent) rtc_write_utc(time(nullptr));
  }
  if (ntp_fresh()) return;
  if (millis() - rtcLastRead >= RTC_REFRESH_MS) rtc_apply();
  if (wifiSaved && millis() - ntpRetry >= NTP_RETRY_MS) {
    ntpRetry = millis();
    if (WiFi.status() == WL_CONNECTED) time_apply_settings();
  }
}

// Verbinden en eerste synchronisatie bij het opstarten, met melding op het scherm.
void time_first_sync() {
  if (!wifiSaved) return;
  show_text("WiFi...", "");
  net_begin();
  unsigned long start = millis();
  bool retried = false;
  while (WiFi.status() != WL_CONNECTED && millis() - start < 30000) {
    delay(100);
    ht1632_keepalive();                       // houd de panelen levend tijdens het wachten
    if (!retried && millis() - start >= 12000) {
      retried = true;
      wifi_connect_saved(true);               // tweede poging met een verse radio
    }
  }
  ntpRetry = millis();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(WiFi.localIP());
    time_apply_settings();                    // SNTP (her)starten nu er netwerk is
    show_text("NTP...", "");
    start = millis();
    while (!ntpSeen && millis() - start < 15000) {
      delay(100);
      ht1632_keepalive();
    }
    show_address(3000);                       // adres van de webinterface
  } else {
    show_wifi_error(6000);
  }
  cls();
}

// Set the clock from the on-device menu or web page (values are LOCAL time)
void time_set_local(int yr, int mon, int day, int hr, int mn) {
  struct tm t = {};
  t.tm_year = yr - 1900; t.tm_mon = mon - 1; t.tm_mday = day;
  t.tm_hour = hr; t.tm_min = mn; t.tm_sec = 0; t.tm_isdst = -1;
  struct timeval tv = { mktime(&t), 0 };
  settimeofday(&tv, nullptr);
  rtcDirty = true;                              // handmatige tijd ook in de RTC zetten
}

static void show_text(const char *a, const char *b) {
  cls();
  for (byte i = 0; a[i]; i++) ht1632_putchar(i * 6, 0, a[i]);
  for (byte i = 0; b[i]; i++) ht1632_putchar(i * 6, 8, b[i]);
}

void time_setup() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.beginTransmission(RTC_ADDR);
  rtcPresent = (Wire.endTransmission() == 0);

#if BOARD_CYD
  sntp_set_time_sync_notification_cb(on_sntp_sync);
#else
  settimeofday_cb(on_time_set);
#endif
  time_apply_settings();                      // also sets TZ for localtime()

  rtc_apply();   // Start from the RTC so the clock shows something right away
}
