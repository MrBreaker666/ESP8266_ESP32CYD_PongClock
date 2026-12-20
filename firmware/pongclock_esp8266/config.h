// ---- Instellingen voor de Pong Clock: ESP8266 (Wemos D1 mini), ESP32 (CYD) en ESP32-S3 (LilyGO T-Deck) ----

// Versie op het opstartscherm en in de Serial-log (max. 11 tekens)
// Nummering: na x.99 volgt (x+1).0, dus v16.99 -> v17.0 (nooit 16.100)
#define FW_NUMBER     "v16.0"                // staat ook achter de naam op de webpagina
#if defined(ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
#define FW_VERSION    "TDK " FW_NUMBER
#elif defined(ESP32)
#define FW_VERSION    "CYD " FW_NUMBER
#else
#define FW_VERSION    "ESP " FW_NUMBER
#endif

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

#if defined(ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
// ---- LilyGO T-Deck / T-Deck Plus (ESP32-S3) ----
// Pinnen volgens LilyGO (utilities.h in github.com/Xinyuan-LilyGO/T-Deck). Scherm-pinnen (ST7789: MOSI 41,
// MISO 38, SCLK 40, CS 12, DC 11, BL 42) staan in User_Setup.h van TFT_eSPI.
#define TDECK_PLUS        1     // 1 = T-Deck Plus, 0 = gewone T-Deck: alleen voor de richting van de touch
                                //     (links/rechts gespiegeld bij de gewone). Kalibreren lost het ook op.
#define TDECK_LILYGO_INIT 1     // 1 = na het starten van het scherm de init-reeks van LilyGO sturen (zelfde
                                //     kleuren/gamma als de fabrieksfirmware, voor T-Deck en T-Deck Plus)
#define PIN_POWERON   10        // voeding van scherm, toetsenbord, touch, SD en LoRa: HOOG
#define PIN_SD_CS     39        // SD-kaart en LoRa zitten op dezelfde SPI-bus als het scherm:
#define PIN_RADIO_CS   9        //   hun CS hoog houden
#define PIN_SDA       18        // I2C: touch (GT911), toetsenbord (0x55) en een optionele DS3231
#define PIN_SCL        8
#define PIN_TOUCH_INT 16
#define PIN_BOOT_BTN   0        // klikken op de trackball = BOOT-knop: in het startscherm A+B, daarna helderheid
#define PIN_TB_UP      3        // trackball (puls per stapje)
#define PIN_TB_DOWN   15
#define PIN_TB_LEFT    1
#define PIN_TB_RIGHT   2
#define KB_ADDR      0x55       // toetsenbord (ESP32-C3): geeft per keer 1 teken, 0 = niets
#define TB_STEPS       2        // trackball: zoveel pulsjes dezelfde kant op = 1 druk op knop A (links) of B (rechts)
#define KEY_PRESS_MS 150        // een toets of trackballbeweging telt als zo lang aanraken van links of rechts

#define DISPLAY_ROTATION 1      // liggend, toetsenbord onder het scherm

// Touch (GT911, capacitief). De klok geeft de positie door als "ruwe" waarde = schermpixel x 10, zodat de
// kalibratie (Klok > Weergave > Aanraken) en de grenzen hieronder hetzelfde werken als bij de CYD.
#define TOUCH_SPLIT_X  1600
#define TOUCH_SWAP_LR  (TDECK_PLUS ? 0 : 1)
#define TOUCH_MIN_Z    1
#define HD_TOUCH_X_MIN 0
#define HD_TOUCH_X_MAX 3200
#define HD_TOUCH_Y_MIN 0
#define HD_TOUCH_Y_MAX 2400
#define HD_TOUCH_FLIP_Y 1

#else
#if defined(ESP32)
// ---- CYD (ESP32-2432S028R) ----
// Scherm-pinnen (ILI9341 op HSPI: MOSI 13, MISO 12, SCLK 14, CS 15, DC 2, BL 21) staan in User_Setup.h van TFT_eSPI.
// AANNAME: standaard CYD-pinnen. Controleer bij een afwijkende versie van het bord.
#define TOUCH_CS    33      // XPT2046 touch op VSPI
#define TOUCH_IRQ   255     // 255 = IRQ-pin (GPIO36) niet gebruiken, gewoon uitlezen (betrouwbaarder)
#define TOUCH_SCLK  25
#define TOUCH_MISO  39
#define TOUCH_MOSI  32
#define PIN_BOOT_BTN 0      // BOOT-knop op het bord: in het startscherm A+B (fabrieksreset), daarna helderheid
#define PIN_RGB_R   4       // RGB-LED achterop (actief laag), wordt uitgezet
#define PIN_RGB_G   16
#define PIN_RGB_B   17
#define PIN_SDA     27      // AANNAME: DS3231 (optioneel) op connector CN1: GPIO27 = SDA
#define PIN_SCL     22      //          en GPIO22 = SCL

// Schermstand: 1 = liggend, 3 = liggend en 180 graden gedraaid. AANNAME: 1 (USB-poort rechts).
#define DISPLAY_ROTATION 1

// Touch: links = knop A, rechts = knop B. De grens is een ruwe XPT2046-waarde (ongeveer 200..3800).
// Zijn A en B omgedraaid, zet TOUCH_SWAP_LR op 1 (of kalibreer: dan is de grens het midden van het scherm). Te gevoelig of reageert niet: TOUCH_MIN_Z aanpassen.
#define TOUCH_SPLIT_X  2000
#define TOUCH_SWAP_LR  0
#define TOUCH_MIN_Z    400
#endif  // CYD
#endif  // T-Deck of CYD

#if defined(ESP32)
// ---- CYD en T-Deck ----
// Virtueel LED-paneel: 48x16 "LED's" midden op het 320x240 scherm.
#define LED_PITCH   6                               // afstand tussen LED's (pixels): 48*6 = 288 breed
#define LED_RADIUS  2                               // straal van een LED; 0 = vierkante LED's
#define LED_X0      ((320 - 48 * LED_PITCH) / 2 + LED_PITCH / 2)
#define LED_Y0      ((240 - 16 * LED_PITCH) / 2 + LED_PITCH / 2)
// LED-kleur: te kiezen in de webinterface (LED_COLOR_NAMES in platform.h). Uitgeschakelde LED's krijgen
// dezelfde kleur, maar zwak (LED_OFF_LEVEL van 256); 0 = onzichtbaar.
#define LED_OFF_LEVEL  36
#define SCREEN_BG      0x0000                       // achtergrond
#define BL_PWM_CHANNEL 0                            // LEDC-kanaal voor de achtergrondverlichting
#define BL_MIN         6                            // laagste PWM (0-255) bij helderheid 0

// Opstart-LED-test (alle LED's even aan). Op het TFT-scherm geen probleem voor de voeding.
#define LED_TEST_ON_BOOT 1

// Lang aanraken van het scherm (waar dan ook) opent het Home Assistant-scherm. Een korte tik blijft knop A
// (links) of B (rechts), maar telt pas bij het loslaten.
#define TOUCH_LONG_MS    800     // zo lang aanraken = Home Assistant-scherm openen
#define TOUCH_TAP_MS     150     // zo lang meldt de klok knop A of B na een korte tik
#define TOUCH_TAP_KEEP_MS 2000   // een tik die nog niemand las, blijft zo lang bewaard
#define TOUCH_LONG_DIRECT_MS 3000  // in een menu: links zo lang vasthouden = Home Assistant
#define TOUCH_DOUBLE_MS  350     // tweede tik binnen zoveel ms na de eerste = dubbele tik (heeft de dubbele tik
                                 // een actie, dan telt een enkele tik pas na deze tijd)
// BOOT-knop (na het opstarten): helderheid, met een balk zoals bij "Licht" in het instellingenmenu
#define HELDER_STEP_MS   250     // vasthouden: elke zoveel ms een stap lichter (0 tot 15 in 4 s)
#define HELDER_SHOW_MS   1000    // na loslaten blijft de balk nog zo lang staan

// Home Assistant-scherm (lang aanraken): bedienen van Home Assistant via de REST API.
// Aanraakpunt -> schermpixel: ruwe XPT2046-waarden van de randen. AANNAME: gangbare CYD-waarden.
// Tik je er telkens naast: kalibreer het scherm (webpagina, Klok > Weergave > Aanraken). Deze waarden gelden
// alleen zolang er niet gekalibreerd is.
#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#define HD_TOUCH_X_MIN   200
#define HD_TOUCH_X_MAX   3700
#define HD_TOUCH_Y_MIN   240
#define HD_TOUCH_Y_MAX   3800
#define HD_TOUCH_FLIP_Y  0       // 1 = boven en onder omgedraaid
#endif
#define HD_LONG_MS       700     // zo lang vasthouden = lang indrukken (lamp: helderheid)
#define HD_TIMEOUT_DEFAULT_S 10  // standaard time-out: zo veel seconden niets aangeraakt = terug naar de klok
#define HD_TIMEOUT_MAX_S 3600    // hoogste time-out op de webpagina (0 = uit)
#define HD_POLL_MS       4000UL  // zo vaak de toestand van de zichtbare entiteiten ophalen
#define HD_CONNECT_MS    1500    // time-out verbinden met Home Assistant (ms)
#define HD_TIMEOUT_MS    2500    // time-out op een antwoord (ms)
#define HD_RETRY_MS      10000UL // na een mislukte verbinding zo lang wachten
#define HD_BACKLIGHT     220     // achtergrondverlichting (0-255) zolang het scherm open is

#else  // ---- ESP8266 (Wemos D1 mini) ----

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

#endif

// Om de zoveel milliseconden worden de instellingen en het beeld naar de HT1632C herstuurd (zelfherstel).
#define KEEPALIVE_MS 1000

// Netwerk: WiFi blijft aan voor de webinterface en Home Assistant
#if defined(ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
#define NET_HOSTNAME      "pongtdeck"                 // http://pongtdeck.local
#define DEFAULT_NAME      "Pong T-Deck"
#define MQTT_PREFIX_BASE  "pongtdeck"                 // MQTT-voorvoegsel: pongtdeck_<chip-id>
#elif defined(ESP32)
#define NET_HOSTNAME      "pongcyd"                   // http://pongcyd.local (basis; een eigen naam komt erachter)
#define DEFAULT_NAME      "Pong CYD"                  // naam zolang er geen eigen naam is ingevuld
#define MQTT_PREFIX_BASE  "pongcyd"                   // MQTT-voorvoegsel: pongcyd_<chip-id> (sinds v15.69)
#else
#define NET_HOSTNAME      "pongklok"                  // http://pongklok.local (basis; een eigen naam komt erachter)
#define DEFAULT_NAME      "Pong Klok"                 // naam zolang er geen eigen naam is ingevuld
#define MQTT_PREFIX_BASE  "pongklok"                  // MQTT-voorvoegsel: pongklok_<chip-id>
#endif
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
#define TIMER_HOLD_MS   1500   // knop zo lang vasthouden = timer stoppen (alleen Wemos)
#define INVADER_STEP_MS   100UL     // snelheid van het figuurtje in de Invader-modus
#define NOTIFY_MS         30000UL   // zo lang knippert een melding
#define NOTIFY_BLINK_MS   500UL     // aan / uit
#define NOTIFY_PAGE_MS    4000UL    // lange melding: volgende pagina na
#define PONG_BLINKS       3         // "Pong knipper op score": zo vaak knippert de nieuwe stand
#define PONG_BLINK_OFF_MS 200UL
#define PONG_BLINK_ON_MS  250UL
#define ICON_TICK_MS      100UL     // bewegende icoontjes: duur van een stap
#define EVENT_PAGE_MS     6000UL    // speciale dag: zo lang per pagina
