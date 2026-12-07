// ---- Instellingen voor de ESP8266 (Wemos D1 mini) Pong Clock ----

// Versie op het opstartscherm en in de Serial-log (max. 11 tekens)
#define FW_NUMBER     "v15.52"               // staat ook achter de naam op de webpagina
#define FW_VERSION    "ESP " FW_NUMBER

// WiFi stel je in via de captive portal: er staan geen WiFi-gegevens in de code.
#define PORTAL_AP_NAME      "PongClock-Setup"
#define PORTAL_TIMEOUT_S    180     // portal sluit na zoveel seconden zonder activiteit

// Standaardwaarden; daarna aan te passen in de portal
#define DEFAULT_TZ          "CET-1CEST,M3.5.0,M10.5.0/3"   // Nederland, automatisch zomer-/wintertijd
#define DEFAULT_NTP         "nl.pool.ntp.org"
#define NTP_SERVER_2        "time.google.com"              // vaste reserveserver
#define NTP_INTERVAL_MS     (60UL * 60UL * 1000UL)         // zo vaak haalt de klok de tijd op
#define MQTT_RESTART_GUARD_MS 10000UL   // zo lang na het verbinden doet de herstartknop in Home Assistant niets
#define NTP_MIN_GAP_MS      15000UL                        // knop "NTP sync": niet vaker dan dit
#define NTP_RETRY_MS        (5UL * 60UL * 1000UL)          // na een mislukte sync: opnieuw proberen
#define RTC_REFRESH_MS      (60UL * 60UL * 1000UL)         // zolang NTP niet lukt: zo vaak de RTC overnemen

// Startscherm
#define BOOT_WINDOW_MS      5000    // zoveel tijd om een knop in te drukken
#define BOOT_HOLD_MS        3000    // zo lang vasthouden

// Pinnen (D1 mini label -> GPIO)
#define PIN_WR     D5   // GPIO14  -> HT1632 WR / CLK  (kabel pin "WR")
#define PIN_DATA   D7   // GPIO13  -> HT1632 DATA
#define PIN_CS1    D6   // GPIO12  -> CS paneel 1
#define PIN_CS2    D0   // GPIO16  -> CS paneel 2
#define PIN_BTN_A  D3   // GPIO0   -> knop A naar GND (niet ingedrukt houden tijdens inschakelen)
#define PIN_BTN_B  D4   // GPIO2   -> knop B naar GND (niet ingedrukt houden tijdens inschakelen)
#define PIN_SDA    D2   // GPIO4   -> DS3231 SDA (optioneel)
#define PIN_SCL    D1   // GPIO5   -> DS3231 SCL (optioneel)

// Wachttijd (microseconden) rond elke klokpuls naar de HT1632C. De ESP8266 is veel sneller dan een
// Arduino Nano; te snel klokken geeft rommel of alleen een paar flauwe regels op het display.
// Werkt het stabiel, dan kun je dit verlagen (minimaal 1) voor een snellere weergave.
#define HT_BIT_DELAY_US  3

// Opstart-LED-test (alle LED's tegelijk aan) trekt veel stroom en kan de voeding laten inzakken.
// Zet op 1 als je voeding sterk genoeg is.
#define LED_TEST_ON_BOOT 0

// Om de zoveel milliseconden worden de instellingen en het beeld naar de HT1632C herstuurd (zelfherstel).
#define KEEPALIVE_MS 1000

// Netwerk: WiFi blijft aan voor de webinterface en Home Assistant
#define NET_HOSTNAME      "pongklok"                  // http://pongklok.local (basis; een eigen naam komt erachter)
#define DEFAULT_NAME      "Pong Klok"                 // naam zolang er geen eigen naam is ingevuld
#define NTP_STALE_MS      (150UL * 60UL * 1000UL)     // zo lang geen NTP: RTC volgen en opnieuw proberen

// Meldingen (Home Assistant of webpagina) en speciale dagen
#define SLEEP_OFF       0      // slaapsoort: scherm uit
#define SLEEP_DIM       1      // slaapsoort: gedimd
#define SLEEP_SMALL     2      // slaapsoort: klok klein
#define NOTIFY_STYLES   4      // meldingsstijlen
#define STYLE_BLINK       0    // tekst knippert
#define STYLE_BOX         1    // rand en tekst branden
#define STYLE_BOX_BLINK   2    // rand brandt, tekst knippert
#define STYLE_BLINK_BOX   3    // rand knippert, tekst brandt
#define MATRIX_FRAME_MS  60    // tijd tussen twee beelden van de Matrix-regen
#define WIFI_RETRY_MS   60000UL  // zo lang geen WiFi: de radio opnieuw opstarten
#define TIMER_MAX_MIN   180    // langste timertijd (minuten)
#define TIMER_ALARM_MS  60000UL  // zo lang staat "TIJD" op het scherm
#define TIMER_SYNC_END  5      // externe timer: in de laatste seconden niet meer bijsturen
#define TIMER_HOLD_MS   1500   // knop zo lang vasthouden = timer stoppen
#define INVADER_STEP_MS   100UL     // snelheid van het figuurtje in de Invader-modus
#define NOTIFY_MS         30000UL   // zo lang knippert een melding
#define NOTIFY_BLINK_MS   500UL     // aan / uit
#define NOTIFY_PAGE_MS    4000UL    // lange melding: volgende pagina na
#define PONG_BLINKS       3         // "Pong knipper op score": zo vaak knippert de nieuwe stand
#define PONG_BLINK_OFF_MS 200UL
#define PONG_BLINK_ON_MS  250UL
#define ICON_TICK_MS      100UL     // bewegende icoontjes: duur van een stap
#define EVENT_PAGE_MS     6000UL    // speciale dag: zo lang per pagina
