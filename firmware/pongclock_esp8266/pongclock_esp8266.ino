/***********************************************************************
Een sketch voor twee borden: Wemos D1 mini (ESP8266, HT1632C-panelen) en ESP32-2432S028R (CYD). Zie platform.h.
ESP v11.1 (Wemos D1 mini / ESP8266), 2026
- Modus en random-stand blijven bewaard na een herstart
- Zolang NTP niet lukt wordt elk uur de tijd uit de RTC overgenomen
ESP v11:
- WiFi via captive portal (WiFiManager), geen WiFi-gegevens meer in de code
- Startscherm: A = setup, B = WiFi wissen, A+B = fabrieksreset (3 sec)
- Instellingen in EEPROM, Nederlandse teksten en woordklok, bugfixes
Gebaseerd op onderstaand werk, onder de GPL.

Pong Clock v 5.1, Oct 2013 by Nick Hall
Distributed under the terms of the GPL.

For help on how to build the pong clock see my blog:
http://123led.wordpress.com/

Release Notes for V5.1.

*Fixed a bug in pong mode where the bat missed ball and it wasn't on the minute
*Fixed a bug in normal and slide mode where the date tens digit wasn't cleared when some months changed
*Fixed a bug where the display was corrupted in digits mode and also in 12hr mode
*Addded lower case font. A tweaked version of the one courtesy of Richard Shipman
*Added full LED test on startup.
*Time is printed to serial port for testing
*Menu and set clock items reordered.


Release Notes for V5.0.

*Tested to be compatible with Arduino IDE 1.6.5
*Normal mode now has seconds
*New slide effect mode 
*Separate setup menu
*New pong “Ready?” message
*Daylight Savings mode (DST ADJ) adds / removes 1 hr
*Time now set on upload
*Various other display and code tweaks. Now using the RTClib from Adafruit

Thanks to all who contributed to this including:
SuperTech-IT over at Instructibles, Kirby Heintzelman, Alexandre Suter, Richard Shipman.

Uses 2x Sure 2416 LED modules, arduino and DS1307 clock chip.
Distributed under the terms of the GPL.
             
Holtek HT1632 LED driver chip code:
As implemented on the Sure Electronics DE-DP016 display board (16*24 dot matrix LED module.)
Nov, 2008 by Bill Westfield ("WestfW")
Copyrighted and distributed under the terms of the Berkely license (copy freely, but include this notice of original author.)
***********************************************************************/

//include libraries
#include "ht1632c.h"                     // Holtek LED driver by WestFW - updated to HT1632C by Nick Hall
#include <pgmspace.h>                    // Flash storage (ESP8266 core)
#include "Font.h"                        // Font library
#include <Wire.h>                        // I2C for optional DS3231
#include "platform.h"                    // ESP8266 (Wemos) of ESP32 (CYD): WiFi, webserver, mDNS, update
#include <time.h>                        // NTP / timezone
#include <sys/time.h>
#include "config.h"                      // Versie, standaardwaarden, pinnen
#include "hadash.h"                      // CYD: typen voor het Home Assistant-scherm
#include <WiFiManager.h>                 // Captive portal (bibliotheek "WiFiManager" van tzapu)
#include <PubSubClient.h>                // MQTT (bibliotheek "PubSubClient" van Nick O'Leary)
#include "logic.h"                       // Tekst, slaaptijden en datums
#include "iconanim.h"                    // Icoontjes voor meldingen, met beweging
#include "settings.h"                    // Instellingen in EEPROM
#include "backup.h"                       // Back-up van de instellingen
#include "wordclock_nl.h"                // Nederlandse woordklok
#if BOARD_CYD
// CYD: elke delay() in de sketch kijkt tussendoor of het scherm lang wordt aangeraakt (Home Assistant-scherm),
// zodat dat ook werkt tijdens de datum, animaties en andere stukken die even wachten (zie hadash.ino).
void cyd_delay(uint32_t ms);
#define delay(ms) cyd_delay(ms)
#endif
bool netBusy = false;                    // net_service() is bezig (webpagina, MQTT): dan geen Home Assistant-scherm openen
// Tekstregels in flash in plaats van in het werkgeheugen (RAM): formaatteksten van snprintf en printf
#define snprintf(b, n, f, ...) snprintf_P((b), (n), PSTR(f), ##__VA_ARGS__)
#define printf(f, ...) printf_P(PSTR(f), ##__VA_ARGS__)

//define constants
#define ASSERT(condition)                // Nothing
#define X_MAX 47                         // Matrix X max LED coordinate (for 2 displays placed next to each other)
#define Y_MAX 15                         // Matrix Y max LED coordinate (for 2 displays placed next to each other)
#define NUM_DISPLAYS 2                   // Num displays for shadow ram data allocation
#define FADEDELAY 30                     // Time to fade display to black
#define NUM_MODES 9                      // Number of clock & display modes (conting zero as the first mode)
#define NUM_SETTINGS_MODES 9             // Number settings modes = 7 (conting zero as the first mode)
#define NUM_DISPLAY_MODES 17              // klokmodi 0..17; Setup = NUM_DISPLAY_MODES + 1
static_assert(NUM_DISPLAY_MODES == 17, "web.ino: live-JS randomlus (i<=17) aanpassen");
#define BAT1_X 2                         // Pong left bat x pos (this is where the ball collision occurs, the bat is drawn 1 behind these coords)
#define BAT2_X 45                        // Pong right bat x pos (this is where the ball collision occurs, the bat is drawn 1 behind these coords)
#define plot(x,y,v)  ht1632_plot(x,y,v)  // Plot LED
#define cls          ht1632_clear        // Clear display
#define SLIDE_DELAY 20                   // The time in milliseconds for the slide effect per character in slide mode. Make this higher for a slower effect
#define NEXT_DATE_MIN 10                 // After the date has been displayed automatically, the next time it's displayed is at least 10 mintues later
#define NEXT_DATE_MAX 15                 // After the date has been displayed automatically, the next time it's displayed is at most 15 mintues later

//global variables
#if BOARD_CYD
// CYD: geen fysieke knoppen meer. Aanraken van de linkerhelft van het scherm = knop A,
// de rechterhelft = knop B (zie touch_side()).
byte touch_side();
bool boot_button_pressed();
static void ht1632_sendcmd(byte d, byte command);     // staan in cyd_display.h
static void ht1632_senddata(byte d, byte address, byte data);
void ht1632_setup();
class Button {
  byte side; bool last; unsigned long t;
public:
  Button(byte s) : side(s), last(false), t(0) {}
  void begin() {}
  bool isPressed() { return touch_side() == side; }
  bool uniquePress() {
    bool now = isPressed();
    if (now && !last && millis() - t > 40) { last = true; t = millis(); Serial.print(F("KNOP ")); Serial.println(side == 1 ? 'A' : 'B'); return true; }
    if (!now) last = false;
    return false;
  }
};
Button buttonA(1);
Button buttonB(2);
#else
static const byte ht1632_data = PIN_DATA;   // Data pin for sure module
static const byte ht1632_wrclk = PIN_WR;    // Write clock pin for sure module
static const byte ht1632_cs[2] = {PIN_CS1, PIN_CS2};  // Chip selects, one per module (DIP switches on the modules must match)

// Minimal debounced button (replaces the AVR Button library)
class Button {
  byte pin; bool last; bool pressedLatched; unsigned long t;
public:
  Button(byte p) : pin(p), last(false), pressedLatched(false), t(0) {}
  void begin() { pinMode(pin, INPUT_PULLUP); }
  bool isPressed() { return digitalRead(pin) == LOW; }
  bool uniquePress() {
    bool now = isPressed();
    if (now && !last && millis() - t > 40) { last = true; t = millis(); Serial.print(F("KNOP ingedrukt op pin ")); Serial.println(pin); return true; }
    if (!now) last = false;
    return false;
  }
};
Button buttonA(PIN_BTN_A);
Button buttonB(PIN_BTN_B);
#define TOUCH_DIRECT()                   // alleen voor de touch van de CYD (cyd_display.h)
#endif

bool wifiSaved = false;                  // staan er WiFi-gegevens in flash?

const char *const MODE_NAMES[] = {
  "Normaal", "Pong", "Cijfers", "Woorden", "Schuif", "Hussel", "Invader", "Matrix", "Domino", "Pac-Man", "Snake", "Kerst", "MQTT", "Weer", "Life", "Lava", "Tetris", "Analoog", "Setup"};
const char* const STYLE_NAMES[NOTIFY_STYLES] = {"Knipperen", "Rand", "Rand + knipperende tekst", "Knipperende rand"};

// verzoeken van webpagina en MQTT, uitgevoerd door run_mode()
int  pendingMode = -1;
bool pendingNyTest = false;
bool pendingDate = false, pendingRefresh = false, pendingPortal = false, pendingRandomStart = false;
bool notifyPending = false;
bool skipPongIntro = false;              // na een melding enz. gaat Pong direct verder
bool sleepWake = false;                  // met een knop wakker gemaakt tijdens de slaapstand
bool brightPreview = false;              // helderheid wordt net met de balk ingesteld: toon precies die waarde
unsigned long restartAt = 0;
bool timerOn = false, alarmOn = false;   // timer: loopt / tijd is om
unsigned long timerStartMs = 0, timerDurMs = 0;
unsigned int timerSerial = 0;            // verandert bij elke start en bij aflopen
char notifyText[MSG_MAX + 1];
int rtc[7];                              // Holds real time clock output
byte clock_mode = 0;                     // Default clock mode. Default = 0 (normal)
byte old_mode = clock_mode;              // Stores the previous clock mode, so if we go to date or whatever, we know what mode to go back to after.
bool ampm = 0;                           // Define 12 or 24 hour time. 0 = 24 hour. 1 = 12 hour 
bool random_mode = 0;                   // Define random mode - changes the display type every few hours. Default = 0 (off)
bool daylight_mode = 0;                // Define if DST is on or off. Default = 0 (off).
time_t change_mode_at = 0;               // tijdstip (epoch) waarop random van modus wisselt; 0 = nog niet gepland
byte brightness = 15;                    // Screen brightness - default is 15 which is brightest.
byte next_display_date;                  // Holds the minute at which the date is automatically next displayed
bool anaRedraw = false;                  // modus Analoog: scherm opnieuw opbouwen (instelling gewijzigd)
static inline bool ana_digital() { return wx._p[1] & 1; }   // modus Analoog: digitale klok erbij

char days[7][4] = {
  " zo"," ma"," di"," wo"," do"," vr"," za"}; // dagafkorting voor normaal, schuif en hussel (0 = zondag); de spatie centreert de regel
char daysfull[7][9]={
  "Zondag", "Maandag", "Dinsdag", "Woensdag", "Donderd.", "Vrijdag", "Zaterdag" };  // max 8 tekens


//intial setup
void setup ()  
{
  Serial.begin(115200);
  Serial.println();
  Serial.println("Pong Clock " FW_VERSION);
#if BOARD_CYD
  Serial.print(F("Reset reden: ")); Serial.println((int)esp_reset_reason());
#else
  Serial.print(F("Reset reden: ")); Serial.println(ESP.getResetReason());
  Serial.println(ESP.getResetInfo());
#endif
  buttonA.begin();
  buttonB.begin();
  WiFi.persistent(false);                // alleen de portal en de reset schrijven WiFi-gegevens
  WiFi.mode(WIFI_OFF);
  settings_load();                       // EEPROM
  ampm = cfg.ampm;
  brightness = cfg.brightness;
  clock_mode = cfg.mode;                 // verder in de laatst gekozen modus
  random_mode = cfg.randomOn;
  ht1632_setup();                        // Setup display (uses flow chart from page 17 of sure datasheet)
  randomSeed(plat_random() ^ ESP.getCycleCount());
  ht1632_sendcmd(0, HT1632_CMD_PWM + brightness);
  ht1632_sendcmd(1, HT1632_CMD_PWM + brightness);

  printver();                            // versiescherm
  byte choice = boot_menu();             // 0 = niets, 1 = setup, 2 = WiFi wissen, 3 = fabrieksreset
  if (choice == BOOT_FACTORY) factory_reset();   // herstart de klok
#if BOARD_CYD
  hd_setup();                            // Home Assistant-scherm: instellingen lezen (hadash.ino)
#endif

  time_setup();                          // RTC (optioneel) + tijdzone
  wifi_update_saved();
  if (choice == BOOT_WIFI) {
    wifi_erase();
    run_portal();
  }
  else if (!wifiSaved) {
    run_portal();                        // eerste start: nog niets opgeslagen
  }
  time_first_sync();

  if (random_mode) set_next_random();    // random aan: nieuwe modus en wisseltijd kiezen
  get_time();                            // rtc[] vullen voordat de eerste modus start

  if (choice == BOOT_SETUP) {
    old_mode = clock_mode;               // na het menu terug naar deze modus
    clock_mode = NUM_DISPLAY_MODES + 1;  // Setup
  }
  cls();
#if BOARD_CYD
  hd_ready();                            // vanaf nu: lang aanraken = Home Assistant-scherm, BOOT = helderheid
#endif
}


// ****** MAIN LOOP ******

void loop ()
{
  //run the clock with whatever mode is set by clock_mode - the default is set at top of code.
  if (clock_mode != 1) skipPongIntro = false;
  switch (clock_mode){
        
  case 0: 
    normal();
    break; 
  case 1: 
    pong(); 
    break;
  case 2: 
    digits(); 
    break;
  case 3: 
    word_clock(); 
    break;
  case 4: 
    slide(); 
    break; 
  case 5: 
    jumble(); 
    break; 
  case 6: 
    invader(); 
    break;
  case 7: 
    matrix_clock(); 
    break;
  case 8: 
    domino_clock(); 
    break;
  case 9: 
    doolhof(); 
    break;
  case 10: 
    snake(); 
    break;
  case 11: 
    kerst(); 
    break;
  case 12: 
    waarden(); 
    break;
  case 13:
    weer();
    break;
  case 14:
    life();
    break;
  case 15:
    lava();
    break;
  case 16:
    blokken();
    break;
  case 17:
    analog_clock();                      // analoog.ino
    break;
  case 18: 
    setup_menu(); 
    break;
  }
}


// ****** DISPLAY-ROUTINES ******



#if BOARD_CYD
#include "cyd_display.h"                 // scherm en touch van de CYD in plaats van de HT1632C-panelen
#else
//ht1632_chipselect / ht1632_chipfree
//Select or de-select a particular ht1632 chip. De-selecting a chip ends the commands being sent to a chip.
//CD pins are active-low; writing 0 to the pin selects the chip.
void ht1632_chipselect(byte chipno)
{
  DEBUGPRINT("\nHT1632(%d) ", chipno);
  digitalWrite(chipno, 0);
  delayMicroseconds(HT_BIT_DELAY_US);
}

void ht1632_chipfree(byte chipno)
{
  DEBUGPRINT(" [done %d]", chipno);
  delayMicroseconds(HT_BIT_DELAY_US);
  digitalWrite(chipno, 1);
}


//ht1632_writebits
//Write bits (up to 8) to h1632 on pins ht1632_data, ht1632_wrclk Chip is assumed to already be chip-selected
//Bits are shifted out from MSB to LSB, with the first bit sent being (bits & firstbit), shifted till firsbit is zero.
void ht1632_writebits (byte bits, byte firstbit)
{
  DEBUGPRINT(" ");
  while (firstbit) {
    DEBUGPRINT((bits&firstbit ? "1" : "0"));
    digitalWrite(ht1632_wrclk, LOW);
    if (bits & firstbit) {
      digitalWrite(ht1632_data, HIGH);
    } 
    else {
      digitalWrite(ht1632_data, LOW);
    }
    delayMicroseconds(HT_BIT_DELAY_US);   // data setup time (ESP8266 is much faster than an AVR)
    digitalWrite(ht1632_wrclk, HIGH);
    delayMicroseconds(HT_BIT_DELAY_US);   // WR high time
    firstbit >>= 1;
  }
}


// ht1632_sendcmd
// Send a command to the ht1632 chip. A command consists of a 3-bit "CMD" ID, an 8bit command, and one "don't care bit".
//   Select 1 0 0 c7 c6 c5 c4 c3 c2 c1 c0 xx Free
static void ht1632_sendcmd (byte d, byte command)
{
  ht1632_chipselect(ht1632_cs[d]);        // Select chip
  ht1632_writebits(HT1632_ID_CMD, 1<<2);  // send 3 bits of id: COMMMAND
  ht1632_writebits(command, 1<<7);        // send the actual command
  ht1632_writebits(0, 1);         	  // one extra dont-care bit in commands.
  ht1632_chipfree(ht1632_cs[d]);          //done
}


//ht1632_senddata
//send a nibble (4 bits) of data to a particular memory location of the
//ht1632.  The command has 3 bit ID, 7 bits of address, and 4 bits of data.
//   Select 1 0 1 A6 A5 A4 A3 A2 A1 A0 D0 D1 D2 D3 Free
//Note that the address is sent MSB first, while the data is sent LSB first!
//This means that somewhere a bit reversal will have to be done to get
//zero-based addressing of words and dots within words.
static void ht1632_senddata (byte d, byte address, byte data)
{
  ht1632_chipselect(ht1632_cs[d]);      // Select chip
  ht1632_writebits(HT1632_ID_WR, 1<<2); // Send ID: WRITE to RAM
  ht1632_writebits(address, 1<<6);      // Send address
  ht1632_writebits(data, 1<<3);         // Send 4 bits of data
  ht1632_chipfree(ht1632_cs[d]);        // Done.
}


//ht1632_setup
//setup the ht1632 chips
void ht1632_setup()
{
  for (byte d=0; d<NUM_DISPLAYS; d++) {
    pinMode(ht1632_cs[d], OUTPUT);

    digitalWrite(ht1632_cs[d], HIGH);  // Unselect (active low)

    pinMode(ht1632_wrclk, OUTPUT);
    pinMode(ht1632_data, OUTPUT);

    ht1632_sendcmd(d, HT1632_CMD_SYSON);    // System on 
    ht1632_sendcmd(d, HT1632_CMD_LEDON);    // LEDs on 
    ht1632_sendcmd(d, HT1632_CMD_COMS01);   // NMOS Output 24 row x 24 Com mode

    for (byte i=0; i<128; i++)
      ht1632_senddata(d, i, 0);  // clear the display!
  }
}


#endif  // BOARD_CYD

//we keep a copy of the display controller contents so that we can know which bits are on without having to (slowly) read the device.
//Note that we only use the low four bits of the shadow ram, since we're shadowing 4-bit memory.  This makes things faster, and we
//use the other half for a "snapshot" when we want to plot new data based on older data...
byte ht1632_shadowram[NUM_DISPLAYS * 96];  // our copy of the display's RAM

// Zelfherstel: stuur elke paar seconden de instellingen opnieuw naar beide HT1632C-chips en schrijf het
// beeldgeheugen terug. Als een chip even spanning verloor (voeding zakt in, of paneel later ingeschakeld
// dan de D1 mini), werkt het display daarna binnen een paar seconden weer.
void ht1632_keepalive()
{
  static unsigned long last = 0;
  if (KEEPALIVE_MS == 0) return;
  if (millis() - last < KEEPALIVE_MS) return;
  last = millis();
  for (byte d = 0; d < NUM_DISPLAYS; d++) {
    ht1632_sendcmd(d, HT1632_CMD_SYSON);
    ht1632_sendcmd(d, HT1632_CMD_LEDON);
    ht1632_sendcmd(d, HT1632_CMD_COMS01);
    ht1632_sendcmd(d, HT1632_CMD_PWM + eff_brightness());
  }
  for (byte d = 0; d < NUM_DISPLAYS; d++) {
    for (byte i = 0; i < 96; i++) ht1632_senddata(d, i, ht1632_shadowram[96*d + i] & 0x0F);
    yield();
  }
}




//plot a point on the display, with the upper left hand corner being (0,0).
//Note that Y increases going "downward" in contrast with most mathematical coordiate systems, but in common with many displays
//No error checking; bad things may happen if arguments are out of bounds!  (The ASSERTS compile to nothing by default
void ht1632_plot (int8_t x, int8_t y, char val)
{

  char addr, bitval;

  ASSERT(x >= 0);
  ASSERT(x <= X_MAX);
  ASSERT(y >= 0);
  ASSERT(y <= y_MAX);

  // buiten beeld niets doen (de grote cijfers tekenen een rij te ver: dat overschreef geheugen)
  if ((byte)x > X_MAX || (byte)y > Y_MAX) return;

  byte d;
  //select display depending on plot values passed in
  if (x >= 0 && x <=23 ) {
    d = 0;
  }  
  if (x >=24 && x <=47) {
    d = 1;
    x = x-24; 
  }   

  /*
   * The 4 bits in a single memory word go DOWN, with the LSB (first transmitted) bit being on top.  However, writebits()
   * sends the MSB first, so we have to do a sort of bit-reversal somewhere.  Here, this is done by shifting the single bit in
   * the opposite direction from what you might expect.
   */

  bitval = 8>>(y&3);  // compute which bit will need set

  addr = (x<<2) + (y>>2);  // compute which memory word this is in 

  if (val) {  // Modify the shadow memory
    ht1632_shadowram[(d * 96)  + addr] |= bitval;
  } 
  else {
    ht1632_shadowram[(d * 96) + addr] &= ~bitval;
  }
  // Now copy the new memory value to the display
  ht1632_senddata(d, addr, ht1632_shadowram[(d * 96) + addr]);
}


//get_shadowram
//return the value of a pixel from the shadow ram.
byte get_shadowram(byte x, byte y)
{
  if (x > X_MAX || y > Y_MAX) return 0;
  byte addr, bitval, d;

  //select display depending on plot values passed in
  if (x >= 0 && x <=23 ) {
    d = 0;
  }  
  if (x >=24 && x <=47) {
    d = 1;
    x = x-24; 
  }  

  bitval = 8>>(y&3);  // compute which bit will need set
  addr = (x<<2) + (y>>2);       // compute which memory word this is in 
  return (0 != (ht1632_shadowram[(d * 96) + addr] & bitval));
}


//snapshot_shadowram
//Copy the shadow ram into the snapshot ram (the upper bits)
//This gives us a separate copy so we can plot new data while
//still having a copy of the old data.  snapshotram is NOT
//updated by the plot functions (except "clear")
void snapshot_shadowram()
{
  for (byte i=0; i< sizeof ht1632_shadowram; i++) {
    ht1632_shadowram[i] = (ht1632_shadowram[i] & 0x0F) | ht1632_shadowram[i] << 4;  // Use the upper bits
  }

}

//get_snapshotram
//get a pixel value from the snapshot ram (instead of
//the actual displayed (shadow) memory
byte get_snapshotram(byte x, byte y)
{

  byte addr, bitval;
  byte d = 0;

  //select display depending on plot values passed in 
  if (x >=24 && x <=47) {
    d = 1;
    x = x-24; 
  }  

  bitval = 128>>(y&3);  // user upper bits!
  addr = (x<<2) + (y>>2);   // compute which memory word this is in 
  if (ht1632_shadowram[(d * 96) + addr] & bitval)
    return 1;
  return 0;
}


//ht1632_clear
//clear the display, and the shadow memory, and the snapshot
//memory.  This uses the "write multiple words" capability of
//the chipset by writing all 96 words of memory without raising
//the chipselect signal.
void ht1632_clear()
{
  char i;
  for(byte d=0; d<NUM_DISPLAYS; d++)
  {
    // Per adres schrijven (zoals de werkende paneel-test) in plaats van de doorlopende schrijfmodus
    for (i = 0; i < 96; i++) {
      ht1632_senddata(d, i, 0);
      ht1632_shadowram[96*d + i] = 0;
    }
    yield();
  }
}


/*
 * fade_down
 * fade the display to black
 */
void fade_down() {
  int intensity;
  for (intensity=eff_brightness(); intensity >= 0; intensity--) {
    ht1632_sendcmd(0, HT1632_CMD_PWM + intensity); //send intensity commands using CS0 for display 0
    ht1632_sendcmd(1, HT1632_CMD_PWM + intensity); //send intensity commands using CS0 for display 1
    delay(FADEDELAY);
  }
  //clear the display and set it to full brightness again so we're ready to plot new stuff
  cls();
  ht1632_sendcmd(0, HT1632_CMD_PWM + eff_brightness());
  ht1632_sendcmd(1, HT1632_CMD_PWM + eff_brightness());
}


/*
 * fade_up
 * fade the display up to full brightness
 */
void fade_up() {
  int intensity;
  for ( intensity=0; intensity < brightness; intensity++) {
    ht1632_sendcmd(0, HT1632_CMD_PWM + intensity); //send intensity commands using CS0 for display 0
    ht1632_sendcmd(1, HT1632_CMD_PWM + intensity); //send intensity commands using CS0 for display 1
    delay(FADEDELAY);
  }
}


/* ht1632_putchar
 * Copy a 5x7 character glyph from the myfont data structure to display memory, with its upper left at the given coordinate
 * This is unoptimized and simply uses plot() to draw each dot.
 */
void ht1632_putchar(byte x, byte y, char c)
{
   
  byte dots;
  //  if (c >= 'A' && c <= 'Z' || (c >= 'a' && c <= 'z') ) {
  //    c &= 0x1F;   // A-Z maps to 1-26
  //  } 
  if (c >= 'A' && c <= 'Z' ) {
    c &= 0x1F;   // A-Z maps to 1-26
  } 
  else if (c >= 'a' && c <= 'z') {
    c = (c - 'a') + 41;   // A-Z maps to 41-67
  } 
  else if (c >= '0' && c <= '9') {
    c = (c - '0') + 31;
  } 
  else if (c == ' ') {
    c = 0; // space
  }
  else if (c == '.') {
    c = 27; // full stop
  }
  else if (c == '\'') {
    c = 28; // single quote mark
  }  
  else if (c == ':') {
    c = 29; // clock_mode selector arrow
  }
  else if (c == '>') {
    c = 30; // clock_mode selector arrow
  }
  else {
    c = 0;   // onbekend teken: spatie
  }

  for (char col=0; col< 5; col++) {
    dots = pgm_read_byte_near(&myfont[c][col]);
    for (char row=0; row < 7; row++) {
      //check coords are on screen before trying to plot
      if ((x >= 0) && (x <= X_MAX) && (y >= 0) && (y <= Y_MAX)){
        
        if (dots & (64>>row)) {     // only 7 rows.
          plot(x+col, y+row, 1);
        } else {
          plot(x+col, y+row, 0);
        }  
      }
    }
  }
}

//ht1632_putbigchar
//Copy a 10x14 character glyph from the myfont data structure to display memory, with its upper left at the given coordinate
//This is unoptimized and simply uses plot() to draw each dot.
void ht1632_putbigchar(byte x, byte y, char c)
{
  byte dots;
  if (c >= 'A' && c <= 'Z' || (c >= 'a' && c <= 'z') ) {
    return;   //return, as the 10x14 font contains only numeric characters 
  } 
  if (c >= '0' && c <= '9') {
    c = (c - '0');
    c &= 0x1F;
  } 

  for (byte col=0; col< 10; col++) {
    dots = pgm_read_byte_near(&mybigfont[c][col]);
    for (char row=0; row < 8; row++) {
      if (dots & (128>>row))   	   
        plot(x+col, y+row, 1);
      else 
        plot(x+col, y+row, 0);
    }

    dots = pgm_read_byte_near(&mybigfont[c][col+10]);
    for (char row=0; row < 8; row++) {
      if (dots & (128>>row))   	   
        plot(x+col, y+row+8, 1);
      else 
        plot(x+col, y+row+8, 0);
    } 
  }  
}


// ht1632_puttinychar
// Copy a 3x5 character glyph from the myfont data structure to display memory, with its upper left at the given coordinate
// This is unoptimized and simply uses plot() to draw each dot.
void ht1632_puttinychar(byte x, byte y, char c)
{
  byte dots;
  if (c >= 'A' && c <= 'Z' || (c >= 'a' && c <= 'z') ) {
    c &= 0x1F;   // A-Z maps to 1-26
  } 
  else if (c >= '0' && c <= '9') {
    c = (c - '0') + 31;
  } 
  else if (c == ' ') {
    c = 0; // space
  }
  else if (c == '.') {
    c = 27; // full stop
  }
  else if (c == '\'') {
    c = 28; // single quote mark
  } 
  else if (c == '!') {
    c = 29; // single quote mark
  }  
  else if (c == '?') {
    c = 30; // single quote mark
  }
  else if (c == '+') {
    c = 41;
  }
  else if (c == '-') {
    c = 42;
  }
  else if (c == ':') {
    c = 43;
  }
  else if (c == ',') {
    c = 44;
  }
  else if (c == '/') {
    c = 45;
  }
  else if (c == '%') {
    c = 46;
  }
  else {
    c = 0;   // onbekend teken: spatie
  }

  for (byte col=0; col< 3; col++) {
    dots = pgm_read_byte_near(&mytinyfont[c][col]);
    for (char row=0; row < 5; row++) {
      if (dots & (16>>row))   	   
        plot(x+col, y+row, 1);
      else 
        plot(x+col, y+row, 0);
    }
  }  
}




//************ CLOCK MODES ***************



// digits()
// show the time in 10x14 characters and update it whilst the loop runs
void digits()
{
  cls();

  char buffer[3];   //for int to char conversion to turn rtc values into chars we can print on screen
  byte offset = 0;  //used to offset the x postition of the digits and centre the display when we are in 12 hour mode and the clock shows only 3 digits. e.g. 3:21
  byte x,y;         //used to draw a clear box over the left hand "1" of the display when we roll from 12:59 -> 1:00am in 12 hour mode. 

  //do 12/24 hour conversion if ampm set to 1
  byte hours = rtc[2];
  if (hours > 12) {
    hours = hours - ampm * 12;
  }
  if (hours < 1) {
    hours = hours + ampm * 12;
  }

  //set the next minute we show the date at
  set_next_date();

  // initially set mins to value 100 - so it wll never equal rtc[1] on the first loop of the clock, meaning we draw the clock display when we enter the function
  byte secs = 100;
  byte mins = 100;

  //run clock main loop as long as run_mode returns true
  while (run_mode()){

    //get the time from the clock chip
    get_time();

    //check to see if the buttons have been pressed    
    if(buttonA.uniquePress()){
      switch_mode(); // pick the new mode via the menu
      return; //exit this mode back to loop(), so the new clock mode function is called.
    }
    if(buttonB.uniquePress()){
      display_date();
      fade_down();
      return; //exit the mode back to loop(), Then we reenter the function and the clock mode starts again. This refreshes the display
    }

    //check whether it's time to automatically display the date
    if (check_show_date()) {
      mins = 100;   // scherm is gewist: tijd en dubbele punt direct opnieuw tekenen
      secs = 100;
    }

    //re draw the display if mins != rtc[1] i.e. if the time has changed from what we had stored in mins, (also trigggered on first entering function when mins is 100)
    if (mins != rtc[1]) {  
         
      //update mins and hours with the new values
      mins = rtc[1];
      hours = rtc[2];
      secs = 100;
      
      //adjust hours of ampm set to 12 hour mode
      if (hours > 12) {
        hours = hours - ampm * 12;
      }
      if (hours < 1) {
        hours = hours + ampm * 12;
      }
      
      itoa(hours,buffer,10);
      
      //if hours < 10 the num e.g. "3" hours, itoa coverts this to chars with space "3 " which we dont want
      if (hours < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }

      //print hours 
      //if we in 12 hour mode and hours < 10, then don't print the leading zero, and set the offset so we centre the display with 3 digits. 
      if (ampm && hours < 10) {
        offset = 5;
        
        //if the time is 1:00am clear the entire display as the offset changes at this time and we need to blank out the old 12:59
        if((hours == 1 && mins == 0) ){
         cls();
        } 
      } 
      else {
        //else no offset and print hours tens digit
        offset = 0;
        
        //if the time is 10:00am clear the entire display as the offset changes at this time and we need to blank out the old 9:59
        if (hours == 10 && mins == 0) {
          cls();
        } 
        
        
        ht1632_putbigchar(0,  1, buffer[0]);
      }
      //print hours ones digit
      ht1632_putbigchar(12 - offset, 1, buffer[1]);


      //print mins
      //add leading zero if mins < 10
      itoa (mins, buffer, 10);
      if (mins < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }
      //print mins tens and ones digits
      ht1632_putbigchar(26 - offset, 1, buffer[0]);
      ht1632_putbigchar(38 - offset, 1, buffer[1]);  
    }

    // dubbele punt knippert per seconde, net als bij Invader.
    // Na het tekenen van de tijd, zodat offset klopt en een cls() hem niet wist.
    if (secs != rtc[0]) {
      secs = rtc[0];
      byte on = !(secs & 1);
      for (byte dx = 0; dx < 2; dx++) {
        for (byte dy = 0; dy < 2; dy++) {
          plot(23 - offset + dx,  4 + dy, on);   //top point
          plot(23 - offset + dx, 10 + dy, on);   //bottom point
        }
      }
    }
  }
  fade_down();
}



// play pong - using the score as the time
void pong(){

  float ballpos_x, ballpos_y;
  byte erase_x = 10;  //holds ball old pos so we can erase it, set to blank area of screen initially.
  byte erase_y = 10;
  float ballvel_x, ballvel_y;
  int bat1_y = 5;  //bat starting y positions
  int bat2_y = 5;  
  int bat1_target_y = 5;  //bat targets for bats to move to
  int bat2_target_y = 5;
  byte bat1_update = 1;  //flags - set to update bat position
  byte bat2_update = 1;
  byte bat1miss, bat2miss; //flags set on the minute or hour that trigger the bats to miss the ball, thus upping the score to match the time.
  byte restart = 1;   //game restart flag - set to 1 initially to setup 1st game
  byte bat_start_range; //y range that bat can be in so it hits the ball - used when we know we need to hit the ball, but want some randomness as to which part of the 6 pixel bat is hit
  byte bat_end_range;
  int shown_hours = -1, shown_mins = -1;  // getoonde stand, om te zien wie er scoort
  int shown_rtc_h = -1, shown_rtc_m = -1; // getoonde tijd (zoals de klok hem kent), om een gemiste minuut te zien
  
  //show "play pong" message and draw pitch line
  pong_setup();
 
  //run clock main loop as long as run_mode returns true
  while (run_mode()){

    if(buttonA.uniquePress()){
      switch_mode();  
      return;
    }
    if(buttonB.uniquePress()){
      display_date();
      fade_down();
      return;
    }

    //if restart flag is 1, setup a new game
    if (restart) {

      // De bal kan al uit zijn voordat de minuut om is (het batje mist vanaf seconde 59). Wacht dan
      // even, anders komt de oude stand weer op het scherm en blijft die een minuut staan.
      get_time();
      for (unsigned long since = millis(); rtc[0] == 59 && millis() - since < 1500; ) {
        delay(20);
        get_time();
      }

      //check whether it's time to automatically display the date
      if (check_show_date()){
        //if date was displayed, we need to redraw the entire display, so run the setup routine
        pong_setup();
      }

      //erase ball pos
      plot (erase_x, erase_y, 0);

      //update score / time
      byte mins = rtc[1];
      byte hours = rtc[2];
      if (hours > 12) {
        hours = hours - ampm * 12;
      }
      if (hours < 1) {
        hours = hours + ampm * 12;
      }

      char buffer[3];

      itoa(hours,buffer,10);
      //fix  - as otherwise if num has leading zero, e.g. "03" hours, itoa coverts this to chars with space "3 ". 
      if (hours < 10) {
        buffer[1] = buffer[0];
        //uncomment the next 5 lines that are commented out if you want to blank the leading hours zero in pong if in 12 hour mode.
        //if (ampm) {
        //  buffer[0] = ' ';
        //}
        //else{
          buffer[0] = '0';
        //}
      }
      ht1632_puttinychar(14, 0, buffer[0] );
      ht1632_puttinychar(18, 0, buffer[1]);

      itoa(mins,buffer,10); 
      if (mins < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      } 
      ht1632_puttinychar(28, 0, buffer[0]);
      ht1632_puttinychar(32, 0, buffer[1]);  

      // "Pong knipper op score": de kant die scoort knippert. Op het hele uur zijn dat de uren.
      if (shown_hours >= 0) {
        if (hours != shown_hours) pong_blink_score(14, hours);
        else if (mins != shown_mins) pong_blink_score(28, mins);
      }
      shown_hours = hours;
      shown_mins = mins;
      shown_rtc_h = rtc[2];
      shown_rtc_m = rtc[1];

      //set ball start pos
      ballpos_x = 23;
      ballpos_y = random (4,12);

      //pick random ball direction
      if (random(0,2) > 0) {
        ballvel_x = 1; 
      } 
      else {
        ballvel_x = -1;
      }
      if (random(0,2) > 0) {
        ballvel_y = 0.5; 
      } 
      else {
        ballvel_y = -0.5;
      }
      //draw bats in initial positions
      bat1miss = 0; 
      bat2miss = 0;
      //reset game restart flag
      restart = 0;

      //short wait before we launch the ball for effect
      delay(400);
    }

    //get the time from the rtc
    get_time();
 
    //if coming up to the minute: secs = 59 and mins < 59, flag bat 2 (right side) to miss the return so we inc the minutes score
    if (rtc[0] == 59 && rtc[1] < 59){
      bat1miss = 1;
    }
    // if coming up to the hour: secs = 59  and mins = 59, flag bat 1 (left side) to miss the return, so we inc the hours score.
    if (rtc[0] == 59 && rtc[1] == 59){
      bat2miss = 1;
    }
    // Was de klok in seconde 59 even bezig (netwerk, MQTT), dan werd de vlag nooit gezet en bleef de
    // oude tijd een hele minuut staan. Loopt de getoonde tijd achter, laat dan alsnog een batje missen.
    if (shown_rtc_m >= 0 && (rtc[1] != shown_rtc_m || rtc[2] != shown_rtc_h)) {
      if (rtc[2] != shown_rtc_h) bat2miss = 1;
      else bat1miss = 1;
    }


    //AI - we run 2 sets of 'AI' for each bat to work out where to go to hit the ball back 

    //very basic AI...
    // For each bat, First just tell the bat to move to the height of the ball when we get to a random location.
    //for bat1
    if (ballpos_x == random(30,41)){// && ballvel_x < 0) {
      bat1_target_y = ballpos_y;
    }
    //for bat2
    if (ballpos_x == random(8,19)){//  && ballvel_x > 0) {
      bat2_target_y = ballpos_y;
    }

    //when the ball is closer to the left bat, run the ball maths to find out where the ball will land
    if (ballpos_x == 23 && ballvel_x < 0) {
  
      byte end_ball_y = pong_get_ball_endpoint(ballpos_x, ballpos_y, ballvel_x, ballvel_y);
      
      //if the miss flag is set,  then the bat needs to miss the ball when it gets to end_ball_y
      if (bat1miss == 1){
        bat1miss = 0;
        if ( end_ball_y >= 8){          // was > 8: op hoogte 8 raakte het batje de bal soms toch
          bat1_target_y = random (0,3); 
        } 
        else {
          bat1_target_y = 8 + random (0,3);              
        }      
      }
       
      //if the miss flag isn't set,  set bat target to ball end point with some randomness so its not always hitting top of bat
      else {
        
        if (end_ball_y <= 5){
          bat_start_range = 0;
        } else {
          bat_start_range = end_ball_y - 5;
        }
        
        //bat end range. if ball <= 10 end range = ball end. else ball end = 10
        if (end_ball_y <= 10){
          bat_end_range = end_ball_y;
        } else {
          bat_end_range = 10; 
        }
        
        bat1_target_y = random(bat_start_range,bat_end_range+1);
      }
    }


    //right bat AI
    //if positive velocity then predict for right bat - first just match ball height

    //when the ball is closer to the right bat, run the ball maths to find out where it will land
    if (ballpos_x == 25 && ballvel_x > 0) {
     
      byte end_ball_y = pong_get_ball_endpoint(ballpos_x, ballpos_y, ballvel_x, ballvel_y);

      //if flag set to miss, move bat out way of ball
      if (bat2miss == 1){
        bat2miss = 0;
        //if ball end point above 8 then move bat down, else move it up- so either way it misses
        if (end_ball_y >= 8){
          bat2_target_y = random (0,3); 
        } else {
          bat2_target_y = 8 + random (0,3);
        }      
      } else {
        
        //set bat target range - i.e. the range of coords bat can be at to where it will still hit the ball. 
        // We pick a random value in this range so the ball doesn't always hit the top pixel of the bat
        //bat is 6 pixels long. values below are top pixel of bat and take into account it's 6 pixel length
        
        // if  ball end 0 bat end pos range = 0 to 0
        // if  ball end 1 bat end pos = 0 to 1
        // if  ball end 2 bat end pos = 0 to 2
        // if  ball end 3 bat end pos = 0 to 3
        // if  ball end 4 bat end pos = 0 to 4
        // if  ball end 5 bat end pos = 0 to 5
        // if  ball end 6 bat end pos = 1 to 6
        // if  ball end 7 bat end pos = 2 up 7
        // if  ball end 8 bat end pos = 3 to 8
        // if  ball end 9 bat end pos = 4 to 9
        // if  ball end 10 bat end pos = 5 to 10
        // if  ball end 11 bat end pos = 6 to 10 
        // if  ball end 12 bat end pos = 7 to 10 
        // if  ball end 13 bat end pos = 8 to 10 
        // if  ball end 14 bat end pos = 9 to 10 
        // if  ball end 15 bat end pos = 10 to 10 
                  
        //bat start range. If ball <= 5 start range = 0. else range = ball end - 5
        if (end_ball_y <= 5){
          bat_start_range = 0;
        } else {
          bat_start_range = end_ball_y - 5;
        }
        
        //bat end range. if ball <= 10 end range = ball end. else ball end = 10
        if (end_ball_y <= 10){
          bat_end_range = end_ball_y;
        } else {
          bat_end_range = 10; 
        }

        bat2_target_y = random(bat_start_range,bat_end_range+1);
      }
    }
    

    //move bat 1 towards target    
    //if bat y greater than target y move down until hit 0 (dont go any further or bat will move off screen)
    if (bat1_y > bat1_target_y && bat1_y > 0 ) {
      bat1_y--;
      bat1_update = 1;
    }

    //if bat y less than target y move up until hit 10 (as bat is 6)
    if (bat1_y < bat1_target_y && bat1_y < 10) {
      bat1_y++;
      bat1_update = 1;
    }
    
    //draw bat 1
    if (bat1_update){
      for (byte i = 0; i < 16; i++){
        if (i - bat1_y < 6 &&  i - bat1_y > -1){
          plot(BAT1_X-1, i , 1);
          plot(BAT1_X-2, i , 1);
        } 
        else {
          plot(BAT1_X-1, i , 0);
          plot(BAT1_X-2, i , 0);
        }
      } 
    }


    //move bat 2 towards target

    //if bat y greater than target y move down until hit 0
    if (bat2_y > bat2_target_y && bat2_y > 0 ) {
      bat2_y--;
      bat2_update = 1;
    }

    //if bat y less than target y move up until hit max of 10 (as bat is 6)
    if (bat2_y < bat2_target_y && bat2_y < 10) {
      bat2_y++;
      bat2_update = 1;
    }

    //draw bat2
    if (bat2_update){
      for (byte i = 0; i < 16; i++){
        if (  i - bat2_y < 6 && i - bat2_y > -1){
          plot(BAT2_X+1, i , 1);
          plot(BAT2_X+2, i , 1);
        } 
        else {
          plot(BAT2_X+1, i , 0);
          plot(BAT2_X+2, i , 0);
        }
      } 
    }

    //update the ball position using the velocity
    ballpos_x =  ballpos_x + ballvel_x;
    ballpos_y =  ballpos_y + ballvel_y;

    //check ball collision with top of screen and reverse the y velocity if hit
    if (ballpos_y <= 0 ){
      ballvel_y = ballvel_y * -1;
      ballpos_y = 0; //make sure value goes no less that 0
    }
    
    //check ball collision with bottom of screen and reverse the y velocity if hit
    if (ballpos_y >= 15){
      ballvel_y = ballvel_y * -1;
      ballpos_y = 15; //make sure value goes no more than 15
    }

    //check for ball collision with bat1. check ballx is same as batx
    //and also check if bally lies within width of bat i.e. baty to baty + 6. We can use the exp if(a < b && b < c) 
    if ((int)ballpos_x == BAT1_X && (bat1_y <= (int)ballpos_y && (int)ballpos_y <= bat1_y + 5) ) { 

      //random if bat flicks ball to return it - and therefor changes ball velocity
      if(!random(0,3)) { //not true == no flick - just straight rebound and no change to ball y vel
        ballvel_x = ballvel_x * -1;
      } 
      else {
        bat1_update = 1;
        byte flick;  //0 = up, 1 = down.

        if (bat1_y > 1 || bat1_y < 8){
          flick = random(0,2);   //pick a random dir to flick - up or down
        }

        //if bat 1 or 2 away from top only flick down
        if (bat1_y <=1 ){
          flick = 0;   //move bat down 1 or 2 pixels 
        } 
        //if bat 1 or 2 away from bottom only flick up
        if (bat1_y >=  8 ){
          flick = 1;  //move bat up 1 or 2 pixels 
        }

        switch (flick) {
          //flick up
        case 0:
          bat1_target_y = bat1_target_y + random(1,3);
          ballvel_x = ballvel_x * -1;
          if (ballvel_y < 2) {
            ballvel_y = ballvel_y + 0.2;
          }
          break;

          //flick down
        case 1:   
          bat1_target_y = bat1_target_y - random(1,3);
          ballvel_x = ballvel_x * -1;
          if (ballvel_y > 0.2) {
            ballvel_y = ballvel_y - 0.2;
          }
          break;
        }
      }
    }


    //check for ball collision with bat2. check ballx is same as batx
    //and also check if bally lies within width of bat i.e. baty to baty + 6. We can use the exp if(a < b && b < c) 
    if ((int)ballpos_x == BAT2_X && (bat2_y <= (int)ballpos_y && (int)ballpos_y <= bat2_y + 5) ) { 

      //random if bat flicks ball to return it - and therefor changes ball velocity
      if(!random(0,3)) {
        ballvel_x = ballvel_x * -1;    //not true = no flick - just straight rebound and no change to ball y vel
      } 
      else {
        bat1_update = 1;
        byte flick;  //0 = up, 1 = down.

        if (bat2_y > 1 || bat2_y < 8){
          flick = random(0,2);   //pick a random dir to flick - up or down
        }
        //if bat 1 or 2 away from top only flick down
        if (bat2_y <= 1 ){
          flick = 0;  //move bat up 1 or 2 pixels 
        } 
        //if bat 1 or 2 away from bottom only flick up
        if (bat2_y >=  8 ){
          flick = 1;   //move bat down 1 or 2 pixels 
        }

        switch (flick) {
          //flick up
        case 0:
          bat2_target_y = bat2_target_y + random(1,3);
          ballvel_x = ballvel_x * -1;
          if (ballvel_y < 2) {
            ballvel_y = ballvel_y + 0.2;
          }
          break;

          //flick down
        case 1:   
          bat2_target_y = bat2_target_y - random(1,3);
          ballvel_x = ballvel_x * -1;
          if (ballvel_y > 0.2) {
            ballvel_y = ballvel_y - 0.2;
          }
          break;
        }
      }
    }
    
    //plot the ball on the screen
    byte plot_x = (int)(ballpos_x + 0.5f);
    byte plot_y = (int)(ballpos_y + 0.5f);

    //take a snapshot of all the led states
    snapshot_shadowram();

    //if the led at the ball pos is on already, dont bother printing the ball.
    if (get_shadowram(plot_x, plot_y)){
      //erase old point, but don't update the erase positions, so next loop the same point will be erased rather than this point which shuldn't be
      plot (erase_x, erase_y, 0);   
    } 
    else {
      //else plot the ball and erase the old position
      plot (plot_x, plot_y, 1);     
      plot (erase_x, erase_y, 0); 
      //reset erase to new pos
      erase_x = plot_x; 
      erase_y = plot_y;
    }

    //check if a bat missed the ball. if it did, reset the game.
    if ((int)ballpos_x == 0 ||(int) ballpos_x == 47){
      restart = 1; 
    } 
    delay(20);
  } 
  fade_down();
}

//pong ball calculation
byte pong_get_ball_endpoint(float tempballpos_x, float  tempballpos_y, float  tempballvel_x, float tempballvel_y) {

  //run calculations until ball hits bat
  while (tempballpos_x > BAT1_X && tempballpos_x < BAT2_X  ){     
    tempballpos_x = tempballpos_x + tempballvel_x;
    tempballpos_y = tempballpos_y + tempballvel_y;
    
    //check for collisions with top / bottom
     if (tempballpos_y <= 0 ){
      tempballvel_y = tempballvel_y * -1;
      tempballpos_y = 0; //make sure value goes no less that 0
    }

    if (tempballpos_y >= 15){
      tempballvel_y = tempballvel_y * -1;
      tempballpos_y = 15; //make sure value goes no more than 15
    }
  }  
  return tempballpos_y; 
}


// laat het getal van twee cijfers op x knipperen (niet tijdens de slaapperiode)
void pong_blink_score(byte x, byte value) {
  if (!ex.pongBlink || sleep_quiet()) return;
  for (byte n = 0; n < PONG_BLINKS; n++) {
    ht1632_puttinychar(x, 0, ' ');
    ht1632_puttinychar(x + 4, 0, ' ');
    delay(PONG_BLINK_OFF_MS);
    ht1632_puttinychar(x, 0, '0' + value / 10);
    ht1632_puttinychar(x + 4, 0, '0' + value % 10);
    delay(PONG_BLINK_ON_MS);
  }
}

//play pong message and draw centre line
void pong_setup(){
  //setup
  cls();
  
  //uncomment for clear screen "wipe" effect
  //flashing_cursor (0,0,47,16,0);

  //uncomment for "Ready? Play Pong!" Message
  if (!skipPongIntro) {
  byte i = 0;
  char intro1[6] = "Klaar";
  while(intro1[i]) {
    delay(25);
    ht1632_puttinychar((i*4)+12, 4, intro1[i]); 
    i++;
  }
  //flashing question mark
  for (byte i = 0; i <2; i++) {
    ht1632_puttinychar(34, 4, '?');
    delay(200);
    ht1632_puttinychar(34, 4, ' ');
    delay(400);
  }

  cls();
  i = 0;
  char intro2[11] = "Pong Time!";
  while(intro2[i]) {
    ht1632_puttinychar((i*4)+6, 4, intro2[i]); 
    i++;
  }
  delay(800); //hold message for a moment
  cls();
  }
  skipPongIntro = false;
  // end "Play Pong!" Message code

  get_time();

  //draw pitch centre line
  byte offset = random(0,2); //offset top centre line randomly, so different led's get used.
  for (byte i = 0; i <16; i++) {

    //uncomment for dotted centre line
    if ( i % 2 == 0 ) { //plot point if an even number
      plot(24, i+offset, 1);
      delay(30);
    }
    // end dotted centre line code

    // uncomment for solid pitch centre line if peferred
    //plot(24, i, 1); 
  } 
 
  delay(120); //delay for effect
}


//Nederlandse woordklok, maximaal 3 regels van 12 kleine tekens
void word_clock() {

  cls();
  byte old_mins = 100; // 100 = bij de eerste ronde altijd tekenen

  //run clock main loop as long as run_mode returns true
  while (run_mode()){ 

    if(buttonA.uniquePress()){
      switch_mode();
      return;
    }
    if(buttonB.uniquePress()){
      display_date();
      fade_down();
      return;
    }

    get_time(); //get the time from the clock chip

    if (rtc[1] != old_mins){
      old_mins = rtc[1];

      char lines[WC_MAX_LINES][WC_LINE_LEN + 1];
      byte n = wordclock_nl(rtc[2], rtc[1], lines);

      fade_down();

      for (byte l = 0; l < n; l++) {
        byte len = strlen(lines[l]);
        byte x = (48 - (len * 4 - 1)) / 2;
        byte y = (n == 1) ? 5 : (n == 2) ? 2 + l * 7 : (l == 0 ? 0 : l == 1 ? 6 : 11);
        for (byte i = 0; i < len; i++) ht1632_puttinychar(x + i * 4, y, lines[l][i]);
      }
    }
    delay (50); 
  }
  fade_down();
}


//show time and date and use a random jumble of letters transition each time the time changes.
void jumble() {

  char allchars[63] = {
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890"    }; //chars to show as part of jumble effect
  char endchar[16]; // the 16 end characters that the clock settles on
  byte counter[16]; //16 counters - one for each character on the display. These each count down from a random number to 0. When they hit 0 the end charater is displayed
  byte mins = 100;
  byte seq[16];
  byte secs = rtc[0]; //seconds
  byte old_secs = secs; //holds old seconds value - from last time seconds were updated o display - used to check if seconds have changed

  cls();
  
  //run clock main loop as long as run_mode returns true
  while (run_mode()){

    get_time();
  
    //check buttons 
    if(buttonA.uniquePress()){
      switch_mode();
      return;      
    }
    if(buttonB.uniquePress()){
      display_date();
      fade_down();
      return;
    }

    //if secs changed then update them on the display
    secs = rtc[0];
    if (secs != old_secs){

      //secs
      char buffer[3];
      itoa(secs,buffer,10);

      //fix - as otherwise if num has leading zero, e.g. "03" secs, itoa coverts this to chars with space "3 ". 
      if (secs < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }

      ht1632_putchar( 30, 0, ':'); //seconds colon
      ht1632_putchar( 36, 0, buffer[0]); //seconds
      ht1632_putchar( 42, 0, buffer[1]); //seconds
      old_secs = secs;
    }

    //if minute changes or show runs out, do the jumble effect
    if (mins != rtc[1]  ) {  

      //fill an arry with 0-15 and randomize the order so we can plot letters in a jumbled pattern rather than sequentially
      for (int i=0; i<16; i++) {
        seq[i] = i;  // fill the array in order
      }
      //randomise out array of numbers 
      for (int i=0; i<(16-1); i++) {
        int r = i + (rand() % (16-i)); // Random remaining position.
        int temp = seq[i]; 
        seq[i] = seq[r]; 
        seq[r] = temp;
      }


      //reset these for comparison next time 
      mins = rtc[1];
      byte hours = rtc[2];   
      if (hours > 12) {
        hours = hours - ampm * 12;
      }
      if (hours < 1) {
        hours = hours + ampm * 12;
      }

      byte dow   = rtc[3]; // the DS1307 outputs 0 - 6 where 0 = Sunday. 
      byte date  = rtc[4];

      byte alldone = 0;

      //set counters to random numbers between 3 - 23. They show a random character until they get to 0, then the correct end char is shown
      for(byte c=0; c<16 ; c++) {
        counter[c] = 3 + random (0,20);
      }

      //set final characters
      char buffer[3];
      itoa(hours,buffer,10);

      //fix - as otherwise if num has leading zero, e.g. "03" hours, itoa coverts this to chars with space "3 ". 
      if (hours < 10) {
        buffer[1] = buffer[0];

        //if we are in 12 hour mode blank the leading zero.
        if (ampm) {
          buffer[0] = ' ';
        }
        else{
          buffer[0] = '0';
        }
      }

      endchar[0] = buffer[0];
      endchar[1] = buffer[1];
      endchar[2] = ':';

      itoa (mins, buffer, 10);
      if (mins < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }

      endchar[3] = buffer[0];
      endchar[4] = buffer[1];

      itoa (date, buffer, 10);
      if (date < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }

      //second colon on top line
      endchar[5] = ':';

      //endchar[5] = ' ';
      //endchar[6] = ' ';
      //endchar[7] = ' ';

      //set bottom line
      endchar[8] = days[dow][0];
      endchar[9] = days[dow][1];
      endchar[10] = days[dow][2];
      endchar[11] = ' ';
      endchar[12] = buffer[0];
      endchar[13] = buffer[1];
      endchar[14] = ' ';
      endchar[15] = ' ';

      byte x = 0;
      byte y = 0;

      //until all counters are 0
      while (alldone < 16){

        //for each char    
        for(byte c=0; c<16 ; c++) {

          //update endchar for seconds during jumble effect - as they may change. rtc[0] is secs from DS1307
          get_time();
          char buffer[3];
          secs = rtc[0];
          itoa(secs,buffer,10);
          //fix - as otherwise if num has leading zero, e.g. "03" secs, itoa coverts this to chars with space "3 ". 
          if (secs < 10) {
            buffer[1] = buffer[0];
            buffer[0] = '0';
          }
          //set seconds as end chars
          endchar[6] = buffer[0];
          endchar[7] = buffer[1];

          //seq
          if (seq[c] < 8) { 
            x = 0;
            y = 0; 
          } 
          else {
            x = 8;
            y = 8;   
          }

          //if counter > 1 then put random char
          if (counter[ seq[c] ] > 0) {
            ht1632_putchar( ( seq[c] -x) * 6, y, allchars[random(0,63)]); //random
            counter[ seq[c] ]--;
          } 

          //if counter == 1 then put final char, the set counter to 0. As we don't want to trigger this 'if' again as we don't want to keep inc'ing alldone.
          //if (counter[ seq[c] ] <= 1) {
          if (counter[ seq[c] ] == 1) {
            ht1632_putchar( (seq[c]-x) * 6, y, endchar[seq[c]]); //final char
            counter[seq[c]] = 0; //set counter to 0
            alldone++; //increment done tally of counters
          } 

          //if counter == 0 then print the char again but don't inc alldone. The only chars that should change are the seconds.
          if (counter[seq[c]] == 0) {
            ht1632_putchar( (seq[c]-x) * 6, y, endchar[seq[c]]);
            ;
          }

          if(buttonA.uniquePress()){
            switch_mode();
            return;      
          }
          if (notifyPending && notify_allowed()) { alldone = 16; break; }
        }
      }
    }
    delay(50);
  } 
  fade_down();
}

void normal() {
  Serial.println(F("modus: normal()"));

  char textchar[16]; // the 16 characters on the display
  byte mins = 100; //mins
  byte secs = rtc[0]; //seconds
  byte old_secs = secs; //holds old seconds value - from last time seconds were updated o display - used to check if seconds have changed

  cls();
 
  //run clock main loop as long as run_mode returns true
  while (run_mode()){ 
  
    get_time();

    //check buttons 
    if(buttonA.uniquePress()){
      switch_mode();
      return;      
    }
    if(buttonB.uniquePress()){
      display_date();
      fade_down();
      return;
    }

    //if secs changed then update them on the display
    secs = rtc[0];
    if (secs != old_secs){

      //secs
      char buffer[3];
      itoa(secs,buffer,10);

      //fix - as otherwise if num has leading zero, e.g. "03" secs, itoa coverts this to chars with space "3 ". 
      if (secs < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }

      ht1632_putchar( 30, 0, ':'); //seconds colon
      ht1632_putchar( 36, 0, buffer[0]); //seconds
      ht1632_putchar( 42, 0, buffer[1]); //seconds
      old_secs = secs;
    }

    //if minute changes change time
    if (mins != rtc[1]) {  

      //reset these for comparison next time 
      mins = rtc[1];
      byte hours = rtc[2];   
      if (hours > 12) {
        hours = hours - ampm * 12;
      }
      if (hours < 1) {
        hours = hours + ampm * 12;
      }

      byte dow  = rtc[3]; // the DS1307 outputs 0 - 6 where 0 = Sunday0 - 6 where 0 = Sunday. 
      byte date = rtc[4];

      //set characters
      char buffer[3];
      itoa(hours,buffer,10);

      //fix - as otherwise if num has leading zero, e.g. "03" hours, itoa coverts this to chars with space "3 ". 
      if (hours < 10) {
        buffer[1] = buffer[0];
        //if we are in 12 hour mode blank the leading zero.
        if (ampm) {
          buffer[0] = ' ';
        }
        else{
          buffer[0] = '0';
        }
      }
      //set hours chars
      textchar[0] = buffer[0];
      textchar[1] = buffer[1];
      textchar[2] = ':';

      itoa (mins, buffer, 10);
      if (mins < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }
      //set mins characters
      textchar[3] = buffer[0];
      textchar[4] = buffer[1];

      //do seconds
      textchar[5] = ':';
      buffer[3];
      secs = rtc[0];
      itoa(secs,buffer,10);

      //fix - as otherwise if num has leading zero, e.g. "03" secs, itoa coverts this to chars with space "3 ". 
      if (secs < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }
      //set seconds
      textchar[6] = buffer[0];
      textchar[7] = buffer[1];   

      //do date
      itoa (date, buffer, 10);
      if (date < 10) {
        buffer[1] = buffer[0];
        buffer[0] = '0';
      }

      //set bottom line
      textchar[8] = days[dow][0];
      textchar[9] = days[dow][1];
      textchar[10] = days[dow][2];
      textchar[11] = ' ';
      textchar[12] = buffer[0];
      textchar[13] = buffer[1];
      textchar[14] = ' ';
      textchar[15] = ' ';

      byte x = 0;
      byte y = 0;

      //print each char 
      for(byte x=0; x<8 ; x++) {
        ht1632_putchar( x * 6, 0, textchar[x]); //top line
        ht1632_putchar( x * 6, 8, textchar[x+8]); //bottom line
      } 
    }
    delay(50);
  } 
  fade_down();
}


//like normal but with slide effect
void slide() {

  byte digits_old[8] = {
    99,99,99,99,99,99,99,99    }; //old values  we store time in. Set to somthing that will never match the time initially so all digits get drawn wnen the mode starts
  byte digits_new[8]; //new digits time will slide to reveal
  byte digits_x_pos[8] = {
    42,36,24,18,6,0,30,24    }; //x pos for which to draw each digit at - last 2 are bottom line

  char old_char[3]; //used when we use itoa to transpose the current digit (type byte) into a char to pass to the animation function (3: startwaarde is 99)
  char new_char[3]; //used when we use itoa to transpose the new digit (type byte) into a char to pass to the animation function

  //old_chars - stores the 3 day chars on the display. We feed these into the slide animation as the current char when these chars are updated. 
  //We sent them as A initially, which are used when the clocl enters the mode and no last chars are stored.
  char old_chars[4] = "AAA";

  //plot the clock colons on the display - these don't change
  cls();
  ht1632_putchar( 12, 0, ':'); 
  ht1632_putchar( 30, 0, ':'); 

  byte old_secs = rtc[0]; //store seconds in old_secs. We compare secs and old secs. WHen they are different we redraw the display

  //run clock main loop as long as run_mode returns true
  while (run_mode()){ 

    get_time();
  
    //check buttons 
    if(buttonA.uniquePress()){
      switch_mode();
      return;      
    }
    if(buttonB.uniquePress()){
      display_date();
      fade_down();
      return;
    }

    //if secs have changed then update the display
    if (rtc[0] != old_secs){
      old_secs = rtc[0];

      //do 12/24 hour conversion if ampm set to 1
      byte hours = rtc[2];
      if (hours > 12) {
        hours = hours - ampm * 12;
      }
      if (hours < 1) {
        hours = hours + ampm * 12;
      }

      //split all date and time into individual digits - stick in digits_new array

      //rtc[0] = secs                        //array pos and digit stored
      digits_new[0] = (rtc[0]%10);           //0 - secs ones
      digits_new[1] = ((rtc[0]/10)%10);      //1 - secs tens
      //rtc[1] = mins
      digits_new[2] = (rtc[1]%10);           //2 - mins ones
      digits_new[3] = ((rtc[1]/10)%10);      //3 - mins tens
      //rtc[2] = hours
      digits_new[4] = (hours%10);           //4 - hour ones
      digits_new[5] = ((hours/10)%10);      //5 - hour tens
      //rtc[4] = date
      digits_new[6] = (rtc[4]%10);           //6 - date ones
      digits_new[7] = ((rtc[4]/10)%10);      //7 - date tens

      //draw initial screen of all chars. After this we just draw the changes.

      //compare top line digits 0 to 5 (secs, mins and hours)
      for (byte i = 0; i <= 5; i++){
        //see if digit has changed...
        if (digits_old[i] != digits_new[i]) {

          //run sequence for each in turn
          for (byte seq = 0; seq <=8 ; seq++){

            //convert digit to string 
            itoa(digits_old[i],old_char,10);
            itoa(digits_new[i],new_char,10);

            //if set to 12 hour mode and we're on digit 5 (hours tens mode) then check to see if this is a zero. If it is, blank it instead so we get 2.00pm not 02.00pm
            if (ampm && i==5){
              if (digits_new[5] == 0) { 
                new_char[0] = ' ';           
              } 
              if (digits_old[5] == 0) { 
                old_char[0] = ' '; 
              }
            }
            //draw the animation frame for each digit
            slideanim(digits_x_pos[i],0,seq,old_char[0],new_char[0]);  
            delay(SLIDE_DELAY);
          }
        }
      }

      //compare date digit 6 (ones) and (7) tens - if either of these change we need to update the date line. We compare date tens as say from Jan 31 -> Feb 01 then ones digit doesn't change
      if ((digits_old[6] != digits_new[6]) || (digits_old[7] != digits_new[7])) {
        //change the day shown. Loop below goes through each of the 3 chars in turn e.g. "MON"
        for (byte day_char = 0; day_char <=2 ; day_char++){
          //run the anim sequence for each char
          for (byte seq = 0; seq <=8 ; seq++){  
            //the day (0 - 6) Read this number into the days char array. the seconds number in the array 0-2 gets the 3 chars of the day name, e.g. m o n
            slideanim(6*day_char,8,seq,old_chars[day_char],days[rtc[3]][day_char]); //6 x day_char gives us the x pos for the char
            delay(SLIDE_DELAY);
          }
          //save the old day chars into the old_chars array at array pos 0-2. We use this next time we change the day and feed it to the animation as the current char. The updated char is fed in as the new char.
          old_chars[day_char] = days[rtc[3]][day_char];
        }

        //change the date tens digit (if needed) and ones digit. (the date ones digit wil alwaus change, but putting this in the 'if' loop makes it a bit neater code wise.)
        for (byte i = 7; i >= 6; i--){
          if (digits_old[i] != digits_new[i]) {
            for (byte seq = 0; seq <=8 ; seq++){
              itoa(digits_old[i],old_char,10);
              itoa(digits_new[i],new_char,10);
              slideanim(digits_x_pos[i],8,seq,old_char[0],new_char[0]);
              delay(SLIDE_DELAY);  
            }
          }
        }

      }//end do date line 


      //save digita array tol old for comparison next loop
      for (byte i = 0; i <= 7; i++){
        digits_old[i] =  digits_new[i];
      }
    }//secs/oldsecs
  }//while loop
  fade_down();
}    


//called by slide
//this draws the animation of one char sliding on and the other sliding off. There are 8 steps in the animation, we call the function to draw one of the steps from 0-7
//inputs are are char x and y, animation frame sequence (0-7) and the current and new chars being drawn.
void slideanim(byte x, byte y, byte sequence, char current_c, char new_c) {

  //  To slide one char off and another on we need 9 steps or frames in sequence...

  //  seq# 0123456 <-rows of the display
  //   |   |||||||
  //  seq0 0123456  START - all rows of the display 0-6 show the current characters rows 0-6
  //  seq1  012345  current char moves down one row on the display. We only see it's rows 0-5. There are at display positions 1-6 There is a blank row inserted at the top
  //  seq2 6 01234  current char moves down 2 rows. we now only see rows 0-4 at display rows 2-6 on the display. Row 1 of the display is blank. Row 0 shows row 6 of the new char
  //  seq3 56 0123  
  //  seq4 456 012  half old / half new char
  //  seq5 3456 01 
  //  seq6 23456 0
  //  seq7 123456 
  //  seq8 0123456  END - all rows show the new char

  //from above we can see...
  //currentchar runs 0-6 then 0-5 then 0-4 all the way to 0. starting Y position increases by 1 row each time. 
  //new char runs 6 then 5-6 then 4-6 then 3-6. starting Y position increases by 1 row each time. 

  //if sequence number is below 7, we need to draw the current char
  if (sequence <7){
    byte dots;
    // if (current_c >= 'A' &&  || (current_c >= 'a' && current_c <= 'z') ) {
    //   current_c &= 0x1F;   // A-Z maps to 1-26
    // } 
    if (current_c >= 'A' && current_c <= 'Z' ) {
      current_c &= 0x1F;   // A-Z maps to 1-26
    } 
    else if (current_c >= 'a' && current_c <= 'z') {
      current_c = (current_c - 'a') + 41;   // A-Z maps to 41-67
    } 
    else if (current_c >= '0' && current_c <= '9') {
      current_c = (current_c - '0') + 31;
    }     
    else if (current_c == ' ') {
      current_c = 0; // space
    }
    else if (current_c == '.') {
      current_c = 27; // full stop
    }
    else if (current_c == '\'') {
      current_c = 28; // single quote mark
    }  
    else if (current_c == ':') {
      current_c = 29; //colon
    }
    else if (current_c == '>') {
      current_c = 30; // clock_mode selector arrow
    }

    byte curr_char_row_max=6-sequence; //the maximum number of rows to draw is 6 - sequence number
    byte start_y = sequence; //y position to start at - is same as sequence number. We inc this each loop

    //plot each row up to row maximum (calculated from sequence number)
    for (byte curr_char_row = 0; curr_char_row <= curr_char_row_max; curr_char_row++){       
      for (byte col=0; col< 5; col++) {
        dots = pgm_read_byte_near(&myfont[current_c][col]);
        if (dots & (64>>curr_char_row))   	    
          plot(x+col, y + start_y, 1); //plot led on
        else 
          plot(x+col, y + start_y, 0);  //else plot led off
      }
      start_y++;//add one to y so we draw next row one down
    }
  }

  //draw a blank line between the characters if sequence is between 1 and 7. If we don't do this we get the remnants of the current chars last position left on the display
  if (sequence >= 1 && sequence <= 7){
    for (byte col=0; col< 5; col++) { 
      plot(x+col, y+ (sequence - 1), 0); //the y position to draw the line is equivalent to the sequence number - 1
    }
  }

  //if sequence is above 2, we also need to start drawing the new char
  if (sequence >= 2){

    //work out char   
    byte dots;
    //if (new_c >= 'A' && new_c <= 'Z' || (new_c >= 'a' && new_c <= 'z') ) {
    //  new_c &= 0x1F;   // A-Z maps to 1-26
    //}
    if (new_c >= 'A' && new_c <= 'Z' ) {
      new_c &= 0x1F;   // A-Z maps to 1-26
    } 
    else if (new_c >= 'a' && new_c <= 'z') {
      new_c = (new_c - 'a') + 41;   // A-Z maps to 41-67
    }  
    else if (new_c >= '0' && new_c <= '9') {
      new_c = (new_c - '0') + 31;
    } 
    else if (new_c == ' ') {
      new_c = 0; // space
    }
    else if (new_c == '.') {
      new_c = 27; // full stop
    }
    else if (new_c == '\'') {
      new_c = 28; // single quote mark
    }  
    else if (new_c == ':') {
      new_c = 29; // clock_mode selector arrow
    }
    else if (new_c == '>') {
      new_c = 30; // clock_mode selector arrow
    }

    byte newcharrowmin = 6 - (sequence-2); //minimumm row num to draw for new char - this generates an output of 6 to 0 when fed sequence numbers 2-8. This is the minimum row to draw for the new char
    byte start_y = 0; //y position to start at - is same as sequence number. we inc it each row

    //plot each row up from row minimum (calculated by sequence number) up to 6
    for (byte newcharrow = newcharrowmin; newcharrow <= 6; newcharrow++){ 
      for (byte col=0; col< 5; col++) {
        dots = pgm_read_byte_near(&myfont[new_c][col]);
        if (dots & (64>>newcharrow))   	     
          plot(x+col, y + start_y, 1); //plot led on
        else 
          plot(x+col, y + start_y, 0); //else plot led off
      }
      start_y++;//add one to y so we draw next row one down
    }
  } 
}


//if the minute matches next_display_date then display the date, and set the next minute the date should be displayed
bool check_show_date(){

  if (ex.autoDate && rtc[1] == next_display_date){
    fade_down();
    display_date();
    fade_down();
    set_next_date();
    return 1; //return true - the date was shown so run whatever setup you need (e.g redraw the pong pitch)
  } 
  else {
    return 0; //the date wasn't shown.
  }

}


//set the next minute the date should be automatically displayed
void set_next_date(){

  get_time();

  next_display_date = rtc[1] + random(NEXT_DATE_MIN, NEXT_DATE_MAX); 
  //check we've not gone over 59
  if (next_display_date >= 59) {
    next_display_date = random(NEXT_DATE_MIN, NEXT_DATE_MAX);
  } 
}


//display_date - print the day of week, date and month with a flashing cursor effect
void display_date()
{

  cls();
  //read the date from the DS1307
 
  byte dow = rtc[3]; // day of week 0 = Sunday
  byte date = rtc[4];
  byte month = rtc[5] - 1; 

  //array of month names to print on the display. Some are shortened as we only have 8 characters across to play with 
  char monthnames[12][9]={
    "januari", "februari", "maart", "april", "mei", "juni", "juli", "augustus", "sept.", "oktober", "november", "december"    };

  //call the flashing cursor effect for one blink at x,y pos 0,0, height 5, width 7, repeats 1
  flashing_cursor(0,0,5,7,1);

  //print the day name
  int i = 0;
  while(daysfull[dow][i])
  {
    flashing_cursor(i*6,0,5,7,0);
    ht1632_putchar(i*6 , 0, daysfull[dow][i]); 
    i++;

    //check for button press and exit if there is one.
    if(buttonA.uniquePress() || buttonB.uniquePress()){
      return;
    }
  }

  //pause at the end of the line with a flashing cursor if there is space to print it.
  //if there is no space left, dont print the cursor, just wait.
  if (i*6 < 48){
    flashing_cursor(i*6,0,5,7,1);  
  } 
  else {
    delay(300);
  }

  //flash the cursor on the next line  
  flashing_cursor(0,8,5,7,0);

  //print the date on the next line: First convert the date number to chars so we can print it with ht1632_putchar
  char buffer[3];
  itoa(date,buffer,10);

  //print the 1st date number
  ht1632_putchar(0, 8, buffer[0]);

  //x position directly after the day number (one digit when the date is under 10)
  byte afterdatex = 6;

  //if date over 9 then print second number
  if (date > 9){
    afterdatex = 12;
    flashing_cursor(6,8,5,7,0); 
    ht1632_putchar(6, 8, buffer[1]);
  }

  //blink cursor after 
  flashing_cursor(afterdatex,8,5,7,1);  

  //replace day name with date on top line - effectively scroll the bottom line up by 8 pixels
  cls(); 

  ht1632_putchar(0, 0, buffer[0]);  //date first digit
  if (date > 9) ht1632_putchar(6, 0, buffer[1]);  //date second digit

  //flash the cursor for a second for effect
  flashing_cursor(afterdatex,0,5,7,0);  

  //print the month name on the bottom row
  i = 0;
  while(monthnames[month][i])
  {  
    flashing_cursor(i*6,8,5,7,0);
    ht1632_putchar(i*6, 8, monthnames[month][i]); 
    i++; 

    //check for button press and exit if there is one.
    if(buttonA.uniquePress() || buttonB.uniquePress()){
      return;
    }
  }

  //blink the cursor at end if enough space after the month name, otherwise juts wait a while
  if (i*6 < 48){
    flashing_cursor(i*6,8,5,7,2);  
  } 
  else {
    delay(1000);
  }
  delay(3000);
}

// display a horizontal bar on the screen at offset xbar by ybar with height and width of xbar, ybar
void levelbar (byte xpos, byte ypos, byte xbar, byte ybar) {
  for (byte x = 0; x <= xbar; x++) {
    for (byte y = 0; y <= ybar; y++) {
      plot(x+xpos, y+ypos, 1);
    }
  }
}

//flashing_cursor
//print a flashing_cursor at xpos, ypos and flash it repeats times 
void flashing_cursor(byte xpos, byte ypos, byte cursor_width, byte cursor_height, byte repeats)
{
  net_service();   // webpagina en MQTT ook tijdens de datumweergave bedienen
  for (byte r = 0; r <= repeats; r++) {    
    for (byte x = 0; x <= cursor_width; x++) {
      for (byte y = 0; y <= cursor_height; y++) {
        plot(x+xpos, y+ypos, 1);
      }
    }

    if (repeats > 0) {
      delay(400);
    } 
    else {
      delay(70);
    }

    for (byte x = 0; x <= cursor_width; x++) {
      for (byte y = 0; y <= cursor_height; y++) {
        plot(x+xpos, y+ypos, 0);
      }
    }   
    //if cursor set to repeat, wait a while
    if (repeats > 0) {
      delay(400); 
    }
  }
}



//************ MENU & MISC ROUTINES ******************

// button_delay
// like regular delay but can be quit by a button press

void button_delay(int wait) {
  int i = 0;
  while ( i < wait){
    //check if a button is pressed, if it is, quit waiting
    if(buttonA.uniquePress() || buttonB.uniquePress()){
      return;
    }
    //else wait a moment
    delay (1);
    i++;
  }
}


//dislpay menu to change the clock mode
void switch_mode() {
  Serial.println(F("switch_mode()"));
  TOUCH_DIRECT();                        // CYD: touch meteen, geen lang aanraken in het menu

  // onthoud de modus waarin we zaten (voor terug na IP of Setup)
  old_mode = clock_mode;

  // selectie op de klok: 0..NUM_DISPLAY_MODES = klokmodi, +1 = IP-adres, +2 = Setup
  // IP staat niet in MODE_NAMES, web, MQTT of random — alleen hier
  byte sel = (clock_mode <= NUM_DISPLAY_MODES) ? clock_mode : 0;
  byte firstrun = 1;
  const byte SEL_IP = NUM_DISPLAY_MODES + 1;
  const byte SEL_SETUP = NUM_DISPLAY_MODES + 2;
  const byte SEL_MAX = SEL_SETUP;

  for (int count = 0; count < 35; count++) {
    if (buttonA.uniquePress() || firstrun == 1) {
      count = 0;
      cls();

      if (firstrun == 0) {
        sel++;
        if (sel > SEL_MAX) sel = 0;
      }

      if (sel == SEL_IP) {
        // direct het IP tonen in de keuzelijst
        if (WiFi.status() != WL_CONNECTED) {
          ht1632_putchar(0, 0, '>');
          const char *msg = "GeenWiFi";
          for (byte i = 0; msg[i]; i++) ht1632_putchar((i + 1) * 6, 0, msg[i]);
        } else {
          IPAddress ip = WiFi.localIP();
          char a[10], b[10];
          snprintf(a, sizeof(a), "%u.%u.", ip[0], ip[1]);
          snprintf(b, sizeof(b), "%u.%u", ip[2], ip[3]);
          // markeer als huidige keuze met een pijl op de eerste regel
          tiny_text(0, 2, ">");
          tiny_text(4, 2, a);
          tiny_text((48 - (strlen(b) * 4 - 1)) / 2, 9, b);
        }
      } else {
        byte cur = (sel == SEL_SETUP) ? (NUM_DISPLAY_MODES + 1) : sel;  // index in MODE_NAMES
        byte nxt = sel + 1;
        if (nxt > SEL_MAX) nxt = 0;
        byte nextName = (nxt == SEL_IP) ? 255 : (nxt == SEL_SETUP ? (NUM_DISPLAY_MODES + 1) : nxt);

        char str_top[10];
        char str_bot[10];
        snprintf(str_top, sizeof(str_top), ">%s", MODE_NAMES[cur]);
        if (nextName == 255) {
          // volgende is IP: toon korte hint
          if (WiFi.status() == WL_CONNECTED) {
            IPAddress ip = WiFi.localIP();
            snprintf(str_bot, sizeof(str_bot), " %u.%u.", ip[0], ip[1]);
          } else {
            snprintf(str_bot, sizeof(str_bot), " (IP)");
          }
        } else {
          snprintf(str_bot, sizeof(str_bot), " %s", MODE_NAMES[nextName]);
        }

        for (byte i = 0; str_top[i]; i++) ht1632_putchar(i * 6, 0, str_top[i]);
        for (byte i = 0; str_bot[i]; i++) ht1632_putchar(i * 6, 8, str_bot[i]);
      }
      firstrun = 0;
    }
    get_time();
    delay(50);
  }

  skipPongIntro = false;
  pendingMode = -1;

  if (sel <= NUM_DISPLAY_MODES) {
    clock_mode = sel;
    cfg.mode = clock_mode;
    settings_save();
  } else if (sel == SEL_IP) {
    // IP nog even rustig tonen, daarna terug naar vorige klokmodus
    show_address(6000);
    clock_mode = (old_mode <= NUM_DISPLAY_MODES) ? old_mode : cfg.mode;
  } else {
    clock_mode = NUM_DISPLAY_MODES + 1;  // Setup
  }
}



//dislpay menu to change the clock settings
void setup_menu() {
  TOUCH_DIRECT();                        // CYD: knop B vasthouden telt door (Licht, Tijd)

  const char* set_modes[] = {
     "Terug", "Random", "24 uur", "Tijd", "Licht", "Zomertd", "WiFi", "Slaap", "Adres", "Knipper"}; 
  if (ampm == 0) { 
    set_modes[2] = "12 uur"; 
  }

  byte setting_mode = 0;
  byte next_setting_mode;
  byte firstrun = 1;

  //loop waiting for button (timeout after 35 loops to return to mode X)
  for(int count=0; count < 35 ; count++) {

    //if user hits button, change the clock_mode
    if(buttonA.uniquePress() || firstrun == 1){

      count = 0;
      cls();

      if (firstrun == 0) { 
        setting_mode++; 
      } 
      if (setting_mode > NUM_SETTINGS_MODES) { 
        setting_mode = 0; 
      }

      //print arrown and current clock_mode name on line one and print next clock_mode name on line two
      char str_top[9];
      char str_bot[9];

      strcpy (str_top, ">");
      strcat (str_top, set_modes[setting_mode]);

      next_setting_mode = setting_mode + 1;
      if (next_setting_mode > NUM_SETTINGS_MODES) { 
        next_setting_mode = 0; 
      }

      strcpy (str_bot, " ");
      strcat (str_bot,  set_modes[next_setting_mode]);
      
      byte i = 0;
      while(str_top[i]) {
        ht1632_putchar(i*6, 0, str_top[i]); 
        i++;
      }

      i = 0;
      while(str_bot[i]) {
        ht1632_putchar(i*6, 8, str_bot[i]); 
        i++;
      }
      firstrun = 0;
    }
    get_time();
    delay(50); 
  }
  
  //pick the mode 
  switch(setting_mode){
    case 0: 
      //exit 
      break;
    case 1: 
      set_random(); 
      break;
    case 2: 
      set_ampm(); 
      break;
    case 3: 
      set_time(); 
      break;
    case 4: 
      set_brightness(); 
      break;
    case 5: 
      set_dst();
      break; 
    case 6: 
      run_portal();            // instellingen aanpassen zonder het netwerk te wissen
      break; 
    case 7: 
      set_sleep();
      break; 
    case 8: 
      show_address(6000);      // IP-adres van de webinterface
      break; 
    case 9: 
      set_pong_blink();        // Pong knipper op score aan/uit
      break; 
  }
    
  //change the clock from mode 6 (settings) back to the one it was in before 
  clock_mode=old_mode;
}


//Zomertijd volgt uit de tijdzone (webpagina of portal); dit menu laat alleen zien of dat automatisch gaat
void set_dst(){
  cls();
  char text_a[9] = "Zomertd ";
  bool autoDst;
  tz_find(cfg.tz, &autoDst);
  char text_b[9];
  strcpy(text_b, autoDst ? "Auto    " : "Uit     ");
  byte i = 0;
  while(text_a[i]) {
    ht1632_putchar((i*6), 0, text_a[i]);
    ht1632_putchar((i*6), 8, text_b[i]);
    i++;
  }
  delay(1500);
}

//run clock main loop as long as run_mode returns true
//Hier worden ook de verzoeken van webpagina en MQTT, meldingen, slaapstand en speciale dagen afgehandeld.
//0 teruggeven = modus verlaten; loop() start daarna de (nieuwe) modus met een schoon scherm.
byte run_mode(){

  if (restartAt && millis() - restartAt > 1000) {
    cls();
    ESP.restart();
  }
  if (pendingPortal) {
    pendingPortal = false;
    run_portal();
    return 0;
  }
  if (alarmOn) {                         // "tijd is om" gaat voor een melding
    timer_run();
    skipPongIntro = true;
    return 0;
  }
  if (notifyPending) {
    if (notify_allowed()) {
      notify_run();
      skipPongIntro = true;
      return 0;
    }
    notifyPending = false;               // slaapstand: meldingen niet tonen
  }
  if (timerOn) {                         // een lopende timer gaat ook voor de slaapstand
    timer_run();
    skipPongIntro = true;
    return 0;
  }
  if (sleep_dark()) {
    sleep_run();
    return 0;
  }
  if (pendingMode >= 0) {
    byte m = pendingMode;
    pendingMode = -1;
    set_clock_mode(m);
    skipPongIntro = false;
    return 0;
  }
  if (pendingRandomStart) {
    pendingRandomStart = false;
    if (random_mode) {
      set_next_random();
      return 0;
    }
  }
  if (pendingDate) {
    pendingDate = false;
    fade_down();
    display_date();
    skipPongIntro = true;
    return 0;
  }
  if (pendingRefresh) {
    pendingRefresh = false;
    skipPongIntro = true;
    return 0;
  }
  if (pendingNyTest) {                   // test vanuit web of Home Assistant
    pendingNyTest = false;
    ny_show(true);
    skipPongIntro = true;
    return 0;
  }
  if (ny_run()) {                        // nieuwjaar: precies op 00:00 en daarna elk uur op 1 januari
    skipPongIntro = true;
    return 0;
  }
  if (events_run()) {
    skipPongIntro = true;
    return 0;
  }

  // random-modus: wissel zodra het afgesproken tijdstip bereikt of al voorbij is. Vroeger moest
  // run_mode() precies in die ene minuut langskomen; werd die minuut gemist (een lange melding, het
  // netwerk, een animatie) dan bleef de klok tot dezelfde minuut de volgende dag in dezelfde modus.
  if (random_mode && time_valid()) {
    time_t now = time(nullptr);
    long interval = constrain((int)ex.randomMins, 1, 1440) * 60L;
    if (!change_mode_at || change_mode_at - now > interval + 60)
      change_mode_at = now + interval;   // nog niet gepland (geen tijd bij het starten) of tijd versprongen
    else if (now >= change_mode_at) {
      set_next_random();
      return 0;
    }
  }
  
  //else return 1 - keep running in this mode
  return 1;

}


//toggle random mode - pick a different clock mode every few hours
void set_random(){
  cls();

  char text_a[9] = "Random  ";
  char text_b[9] = "Aan     ";
  char text_c[9] = "Uit     ";
  byte i = 0;

  //if random mode is on, turn it off
  if (random_mode){

    //turn random mode off
    random_mode = 0;

    //print a message on the display
    while(text_a[i]) {
      ht1632_putchar((i*6), 0, text_a[i]);
      ht1632_putchar((i*6), 8, text_c[i]);
      i++;
    }
  } else {
    //turn randome mode on. 
    random_mode = 1;
    
    //set hour mode will change
    set_next_random();
  
    //print a message on the display
    while(text_a[i]) {
      ht1632_putchar((i*6), 0, text_a[i]);
      ht1632_putchar((i*6), 8, text_b[i]);
      i++;
    }  
  } 
  cfg.randomOn = random_mode;
  settings_save();
  delay(1500); //leave the message up for a second or so
}


//Pong knipper op score aan/uit vanuit het knoppenmenu
void set_pong_blink(){
  cls();
  apply_pong_blink(!ex.pongBlink);
  const char *top = "Knipper";
  const char *bot = ex.pongBlink ? "Aan" : "Uit";
  for (byte i = 0; top[i]; i++) ht1632_putchar(i*6, 0, top[i]);
  for (byte i = 0; bot[i]; i++) ht1632_putchar(i*6, 8, bot[i]);
  delay(1500);
}

//set the next hour the clock will change mode when random mode is on
void set_next_random(){
  // volgende wissel over randomMins minuten, als echt tijdstip (loopt dus ook door de nacht en de
  // slaapstand heen en wordt niet gemist als de klok die minuut net met iets anders bezig is)
  get_time();
  int interval = ex.randomMins;
  if (interval < 1) interval = 1;
  if (interval > 1440) interval = 1440;
  change_mode_at = time_valid() ? time(nullptr) + (time_t)interval * 60 : 0;

  // kies een modus uit het random-masker (bit i = modus i), liefst een andere dan de huidige:
  // anders lijkt het alsof de klok niet wisselt
  uint32_t mask = rmask_get() & RANDOM_MASK_ALL;
  if (!mask) mask = RANDOM_MASK_DEFAULT;
  byte modes[NUM_DISPLAY_MODES + 1];
  byte n = 0;
  for (byte i = 0; i <= NUM_DISPLAY_MODES; i++)
    if ((mask & (1UL << i)) && i != clock_mode) modes[n++] = i;
  if (n) clock_mode = modes[random(0, n)];   // n == 0: alleen de huidige modus doet mee, blijven staan
  Serial.printf("random: modus %d, volgende wissel over %d min\n", clock_mode, interval);
}


//set 12 or 24 hour clock
void set_ampm() {

  // AM/PM or 24 hour clock mode - flip the bit (makes 0 into 1, or 1 into 0 for ampm mode)
  ampm = (ampm ^ 1);
  cfg.ampm = ampm;
  settings_save();

  cls();

  //print confirmation message
  char text_a[8] = "24 uur ";
  char text_b[8] = "12 uur ";

  byte i = 0;

  if (ampm == 0){
    while(text_a[i]) {
      ht1632_putchar((i*6)+3 , 4, text_a[i]);
      i++;
    }
  } 
  else {
    while(text_a[i]) {
      ht1632_putchar((i*6)+3 , 4, text_b[i]);
      i++;
    } 
  }  
  delay(1500);
  cls();
}


//change screen brightness
void set_brightness() {

  cls();

  // in de gedimde slaapperiode stel je hier de dim-helderheid in (die zie je dan ook)
  bool night = bright_night();
  byte day = brightness;
  if (night) brightness = ex.dimLevel;
  brightPreview = true;
  ht1632_sendcmd(0, HT1632_CMD_PWM + brightness);
  ht1632_sendcmd(1, HT1632_CMD_PWM + brightness);

  //print "brightness"
  byte i = 0;
  char text[7] = "Licht";
  if (night) strcpy(text, "Dim");
  while(text[i]) {
    ht1632_putchar((i*6)+6, 0, text[i]);
    i++;
  }

  //wait for button input
  while (!buttonA.uniquePress()) {

    levelbar (1,8,brightness*3,6);    //display the brightness level as a bar
    while (buttonB.isPressed()) {

      if(brightness == 15) { 
        brightness = 0;
        cls (); 
      } 
      else {
        brightness++; 
      }
      //print the new value 
      i = 0;
      while(text[i]) {
        ht1632_putchar((i*6)+6, 0, text[i]);
        i++;
      }
      levelbar (1,8,brightness*3,6);    //display the brightness level as a bar 
      ht1632_sendcmd(0, HT1632_CMD_PWM + brightness);    //immediately change the 
      ht1632_sendcmd(1, HT1632_CMD_PWM + brightness);    //brightness on both panels
      delay(150);
    }
    get_time();
    delay(10);
  }
  brightPreview = false;
  if (night) { ex.dimLevel = brightness; brightness = day; }
  else cfg.brightness = brightness;
  settings_save();
  ht1632_sendcmd(0, HT1632_CMD_PWM + eff_brightness());
  ht1632_sendcmd(1, HT1632_CMD_PWM + eff_brightness());
}


//power up led test & display software version number
void printver(){

  byte i = 0;
  char ver_top[16] = "Pong Clock";
  char ver_lower[16] = FW_VERSION;

  //test all leds (zware belasting voor de voeding; zet LED_TEST_ON_BOOT op 1 in config.h om aan te zetten)
  #if LED_TEST_ON_BOOT
  for (byte x=0; x<48; x++){
    for (byte y=0; y<16; y++){
      plot(x,y,1);
    }
  }
  delay(1000);
  fade_down();
  #endif

  //draw box
  for (byte x=0; x<48; x++){
    plot(x,0,1);
    plot(x,15,1);
  }
  for (byte y=0; y<15; y++){
    plot(0,y,1);
    plot(47,y,1);
  }
  
  //top line
  while(ver_top[i]) {
    ht1632_puttinychar((i*4)+2, 2, ver_top[i]);
    delay(35);
    i++;
  }

  i=0;
  //bottom line
  while(ver_lower[i]) {
    ht1632_puttinychar((i*4)+2, 9, ver_lower[i]);
    delay(35);
    i++;
  }

  delay(4000);
  fade_down();
  // end version message
}




//************* DS1307 ROUTINES ****************


//set time and date routine
void set_time() {

  cls();

  //fill settings with current clock values read from clock
  get_time();
  byte set_min   = rtc[1];
  byte set_hr    = rtc[2];
  byte set_date  = rtc[4];
  byte set_mnth  = rtc[5];
  int  set_yr    = rtc[6]; 

  if (set_yr < 2026) set_yr = 2026;   // klok nog niet gelijkgezet: niet vanaf 1970 tellen

  //Set function - we pass in: which 'set' message to show at top, current value, reset value, and rollover limit.
  set_date = set_value(2, set_date, 1, 31);
  set_mnth = set_value(3, set_mnth, 1, 12);
  set_yr   = set_value(4, set_yr, 2026, 2099);
  set_hr   = set_value(1, set_hr, 0, 23);
  set_min  = set_value(0, set_min, 0, 59);

  time_set_local(set_yr, set_mnth, set_date, set_hr, set_min);
  
  cls();
}


//used to set min, hr, date, month, year values. pass 
//message = which 'set' message to print, 
//current value = current value of property we are setting
//reset_value = what to reset value to if to rolls over. E.g. mins roll from 60 to 0, months from 12 to 1
//rollover limit = when value rolls over
int set_value(byte message, int current_value, int reset_value, int rollover_limit){

  cls();
  char messages[7][9]   = {
    "Minuten", "Uur", "Dag", "Maand", "Jaar", "Van uur", "Tot uur"};

  //Print "set xyz" top line
  byte i = 0;
  while(messages[message][i])
  {
    ht1632_putchar(i*6 , 0, messages[message][i]); 
    i++;
  }

  //print digits bottom line
  char buffer[5] = "    ";
  itoa(current_value,buffer,10);
  ht1632_putchar(0 , 8, buffer[0]); 
  ht1632_putchar(6 , 8, buffer[1]); 
  ht1632_putchar(12, 8, buffer[2]); 
  ht1632_putchar(18, 8, buffer[3]); 

  delay(300);
  //wait for button input
  while (!buttonA.uniquePress()) {

    while (buttonB.isPressed()){

      if(current_value < rollover_limit) { 
        current_value++;
      } 
      else {
        current_value = reset_value;
      }
      //print the new value
      itoa(current_value, buffer ,10);
      ht1632_putchar(0 , 8, buffer[0]); 
      ht1632_putchar(6 , 8, buffer[1]);
      ht1632_putchar(12, 8, buffer[2]);
      ht1632_putchar(18, 8, buffer[3]);
      
      delay(150);
    }
    get_time();                // netwerk en panelen bijhouden; voorkomt ook een watchdog-reset
    delay(10);
  }
  return current_value;
}


//Get the local time (system clock, kept in sync via NTP)
void get_time()
{
  static unsigned long lastCall = 0;     // lange pauzes in de lus melden, om haperingen op te sporen
  unsigned long nowMs = millis();
  if (lastCall && nowMs - lastCall > 3000) Serial.printf("pauze: %lu ms zonder get_time (modus %d)\n", nowMs - lastCall, clock_mode);
  lastCall = nowMs;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  time_service();
  ht1632_keepalive();
  rtc[6] = lt.tm_year + 1900;
  rtc[5] = lt.tm_mon + 1;
  rtc[4] = lt.tm_mday;
  rtc[3] = lt.tm_wday;     // 0 = Sunday
  rtc[2] = lt.tm_hour;
  rtc[1] = lt.tm_min;
  rtc[0] = lt.tm_sec;
  static int lastPrintedSec = -1;
  if (rtc[0] != lastPrintedSec) {
    lastPrintedSec = rtc[0];
    Serial.printf("tijd %04d-%02d-%02d %02d:%02d:%02d  heap %u\n", rtc[6], rtc[5], rtc[4], rtc[2], rtc[1], rtc[0], ESP.getFreeHeap());
  }
  net_service();               // webpagina en MQTT
#if BOARD_CYD
  hd_service();                // lang aanraken: Home Assistant-scherm, BOOT-knop: helderheid (hadash.ino)
#endif
  yield();
}






