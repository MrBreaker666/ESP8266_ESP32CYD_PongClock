// Paneel-test voor 2x Sure 2416 (HT1632C) op een Wemos D1 mini. GEEN WiFi, geen klok.
// Doel: uitzoeken of de bedrading/het signaal betrouwbaar is, los van de rest van de code.
//
// Elke 2 seconden wisselt het patroon:
//   1. beide panelen helemaal aan
//   2. alleen paneel 1 aan (CS1)
//   3. alleen paneel 2 aan (CS2)
//   4. dambord
//   5. omgekeerd dambord
//   6. alles uit
// Open de Serial Monitor op 115200 baud om te zien welk patroon actief is.

#include <Arduino.h>

#define PIN_WR    D5
#define PIN_DATA  D7
const uint8_t CS[2] = { D6, D0 };
#define DLY 5   // microseconden rond elke klokpuls

void wbits(uint8_t bits, uint8_t first) {
  while (first) {
    digitalWrite(PIN_WR, LOW);
    digitalWrite(PIN_DATA, (bits & first) ? HIGH : LOW);
    delayMicroseconds(DLY);
    digitalWrite(PIN_WR, HIGH);
    delayMicroseconds(DLY);
    first >>= 1;
  }
}

void cmd(uint8_t d, uint8_t c) {
  digitalWrite(CS[d], LOW);
  delayMicroseconds(DLY);
  wbits(4, 1 << 2);     // ID: command
  wbits(c, 1 << 7);
  wbits(0, 1);          // don't care bit
  delayMicroseconds(DLY);
  digitalWrite(CS[d], HIGH);
}

void wr(uint8_t d, uint8_t addr, uint8_t data) {
  digitalWrite(CS[d], LOW);
  delayMicroseconds(DLY);
  wbits(5, 1 << 2);     // ID: write
  wbits(addr, 1 << 6);
  wbits(data, 1 << 3);
  delayMicroseconds(DLY);
  digitalWrite(CS[d], HIGH);
}

void initChip(uint8_t d) {
  cmd(d, 0x01);         // system on
  cmd(d, 0x03);         // LEDs on
  cmd(d, 0x24);         // commons option (zoals de Pong Clock)
  cmd(d, 0xA0 + 15);    // helderheid maximaal
}

void fill(uint8_t d, uint8_t a, uint8_t b) {
  for (uint8_t addr = 0; addr < 96; addr++) {
    wr(d, addr, (addr & 1) ? b : a);
    yield();
  }
}

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < 2; i++) { pinMode(CS[i], OUTPUT); digitalWrite(CS[i], HIGH); }
  pinMode(PIN_WR, OUTPUT);
  pinMode(PIN_DATA, OUTPUT);
  digitalWrite(PIN_WR, HIGH);
  Serial.println("\nPaneel-test gestart");
}

uint8_t step = 0;

void loop() {
  initChip(0);
  initChip(1);
  switch (step) {
    case 0: Serial.println("1: beide aan");        fill(0, 0xF, 0xF); fill(1, 0xF, 0xF); break;
    case 1: Serial.println("2: alleen paneel 1");  fill(0, 0xF, 0xF); fill(1, 0x0, 0x0); break;
    case 2: Serial.println("3: alleen paneel 2");  fill(0, 0x0, 0x0); fill(1, 0xF, 0xF); break;
    case 3: Serial.println("4: dambord");          fill(0, 0x5, 0xA); fill(1, 0x5, 0xA); break;
    case 4: Serial.println("5: omgekeerd dambord");fill(0, 0xA, 0x5); fill(1, 0xA, 0x5); break;
    case 5: Serial.println("6: alles uit");        fill(0, 0x0, 0x0); fill(1, 0x0, 0x0); break;
  }
  step = (step + 1) % 6;
  delay(2000);
}
