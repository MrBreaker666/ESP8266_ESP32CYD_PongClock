# Pong Klok op de LilyGO T-Deck (en T-Deck Plus)

Dezelfde sketch als voor de Wemos en de CYD (`firmware/pongclock_esp8266`). Kies je in de Arduino IDE een
**ESP32-S3**, dan bouwt hij voor de T-Deck. ESP32 = CYD, ESP8266 = Wemos, zoals altijd.

**Stand:** v15.93 is op echte hardware getest op een T-Deck en werkt, met de standaardinstelling voor de touch.
Of het een gewone T-Deck of een Plus was, is nog niet zeker (zie *Aannames*).

## Installeren met Launcher

1. Zet `pongclock_tdeck_volledig_vX.bin` op de SD-kaart (uit de release, de webflasher of `tools/maak_bin`).
2. In Launcher: **SD** > kies het bestand > **Install**.
3. Eerste start: verbind met WiFi via `PongClock-Setup`, net als bij de CYD.

Waarom het *volledige* bestand: daarin zit ook de partitietabel. Launcher leest daaruit dat de klok een
`spiffs`-partitie nodig heeft en maakt die aan. Daar bewaart de klok de instellingen van het Home Assistant-scherm
en de touchkalibratie. Met alleen de app-bin maakt Launcher die partitie niet aan.

Zonder Launcher kun je hetzelfde bestand via USB flashen vanaf adres 0x0, of met de webflasher (ESP32-S3 wordt
herkend als T-Deck).

`pongclock_tdeck_vX.bin` is alleen het programma, voor **Systeem > Firmware bijwerken** op de webpagina, **maar
alleen als de klok niet onder Launcher draait**. Onder Launcher weigert de klok een update via de webpagina: zo'n
update zou in de partitie van een ander Launcher-programma kunnen schrijven. Werk hem dan bij via Launcher.

## Bediening

| Wat | Doet |
|---|---|
| Tik links of rechts op het scherm | knop A of knop B (zoals bij de CYD, gebaren instelbaar) |
| Scherm vasthouden | Home Assistant-scherm |
| Toets **A** of **B** | knop A of knop B |
| Toets **H** | Home Assistant-scherm |
| Trackball naar links of rechts | knop A of knop B |
| Klik op de trackball | de BOOT-knop: in het startscherm A+B (setup/reset), daarna helderheid |

Toetsenbordverlichting (vanaf v15.97): standaard **uit**. Kies Uit, Laag, Midden of Hoog onder *Klok > Weergave >
Toetsenbordverlichting* of in Home Assistant (`select.<klok>_toetsenbordverlichting`). Alt+B op het toetsenbord zet
hem ook aan of uit, tot de klok opnieuw start. Werkt alleen als de toetsenbordfirmware het helderheidscommando van
LilyGO kent (vanaf eind 2024).

Houd de trackball **niet** ingedrukt terwijl je de T-Deck aanzet: dan start hij in de downloadstand.

Naam en adres: standaard "Pong T-Deck", `http://pongtdeck.local`, MQTT-voorvoegsel `pongtdeck_`.

## Zelf bouwen in de Arduino IDE

Zelfde borden en bibliotheken als voor de CYD: esp32 **2.0.17**, TFT_eSPI 2.5.43, WiFiManager 2.0.17 en
PubSubClient 2.8. De touch (GT911) leest de klok zelf uit, daar is geen bibliotheek voor nodig.

**User_Setup.h:** kopieer [`hardware/cyd/User_Setup.h`](../cyd/User_Setup.h) over
`Documenten\Arduino\libraries\TFT_eSPI\User_Setup.h`. Dit ene bestand werkt voor de CYD én de T-Deck en kiest
zelf op basis van het board. Een oudere CYD-versie van dat bestand werkt **niet** voor de T-Deck (zwart scherm:
`USE_FSPI_PORT` ontbreekt).

**Board:** ESP32S3 Dev Module, met onder Tools:

| Instelling | Waarde |
|---|---|
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |
| Partition Scheme | Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS) |

Voor Launcher heb je het volledige bestand nodig. `tools/maak_bin.bat` / `maak_bin.sh` (keuze 4) maken dat
meteen. Met de IDE zelf: **Sketch > Export Compiled Binary** en daarna samenvoegen met esptool (zit in de esp32-core):

```
esptool --chip esp32s3 merge_bin -o pongclock_tdeck_volledig.bin --flash_mode dio --flash_freq 80m --flash_size 16MB ^
  0x0 pongclock_esp8266.ino.bootloader.bin 0x8000 pongclock_esp8266.ino.partitions.bin ^
  0xe000 boot_app0.bin 0x10000 pongclock_esp8266.ino.bin
```

`boot_app0.bin` staat in `...\Arduino15\packages\esp32\hardware\esp32\2.0.17\tools\partitions\`.

## Wat is er anders dan bij de CYD

- `platform.h`: ESP32-S3 = T-Deck (`BOARD_TDECK`). De T-Deck gebruikt verder de CYD-code (`BOARD_CYD` = bord met
  TFT-scherm). De firmwarecontrole herkent ESP32-S3-bestanden, zodat een T-Deck-bin niet op een CYD belandt (en omgekeerd).
- `config.h`: pinnen van de T-Deck (volgens LilyGO), naam, hostnaam en MQTT-voorvoegsel.
- `cyd_display.h`: pin 10 (voeding) hoog, SD- en LoRa-CS hoog (gedeelde SPI-bus), init-reeks van LilyGO voor het
  ST7789-scherm, GT911-touch via I2C (18/8), toetsenbord (I2C 0x55) en trackball.
- `webota.ino`: geen update via de webpagina als Launcher aanwezig is.

## Aannames

- **Touchrichting:** de gewone T-Deck en de Plus spiegelen links en rechts verschillend (bron: Launcher-code).
  Standaard staat hij op de **Plus** (`TDECK_PLUS 1` in `config.h`). Zijn A en B omgedraaid of tik je ernaast,
  kalibreer dan via de webpagina (Klok > Weergave > Aanraken), of zet `TDECK_PLUS` op 0.
- **Scherm:** de init-reeks van LilyGO staat aan (`TDECK_LILYGO_INIT`). Kleuren verkeerd? Zet in `User_Setup.h`
  `TFT_RGB` op `TFT_BGR`, of zet `TDECK_LILYGO_INIT` op 0.
- **Launcher:** de Launcher van bmorcelli (github.com/bmorcelli/Launcher). Na een herstart van de klok zie je
  mogelijk eerst even het startscherm van Launcher.
- **Accu (Plus):** de klok toont de accustand niet. Het scherm blijft aan zoals bij de CYD.
