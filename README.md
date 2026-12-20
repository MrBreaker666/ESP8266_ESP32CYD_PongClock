# Pong Clock for ESP8266 (Wemos D1 mini) and ESP32 (CYD)

> **One version, two boards.** The same sketch builds for the **Wemos D1 mini (ESP8266)** with two LED panels and for the **ESP32-2432S028R "Cheap Yellow Display" (CYD)** with a 2.8" touch screen. Flash it without the Arduino IDE with the **[web flasher](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/)**, which detects the board. See [Flashing and updating](#flashing-and-updating) and [CYD version](#cyd-version-esp32-2432s028r).

## Which one is for you?

- **CYD (ESP32-2432S028R): a Home Assistant remote control with a great clock.** A long touch (by default) switches from the clock to a touch screen with your own Home Assistant pages: tiles for lights, switches, scenes, media and sensors, rows of buttons that call any Home Assistant action, and detail screens for thermostats, covers (with a position slider) and number entities. Your existing dashboards can be imported from Home Assistant and picked page by page.
- **Wemos D1 mini (ESP8266): a Home Assistant monitor with a great clock.** Two amber LED panels show the clock in 18 modes, plus values, weather and messages sent from Home Assistant. Over MQTT discovery the clock shows up in Home Assistant as a device, so you can see and control its mode, brightness, messages, timer and more from there.

| | CYD (ESP32-2432S028R) | Wemos D1 mini (ESP8266) |
|---|---|---|
| **Display** | 2.8" 320x240 colour TFT, draws the 48x16 LED clock (LED colour selectable) | 2 x Sure 2416 LED panels, 48x16 amber LEDs |
| **Input** | resistive touch: tap left, tap right, double tap and hold, each with its own action (default: button A, button B, stop timer, Home Assistant screen); BOOT button = brightness | 2 push buttons (A and B) |
| **Home Assistant** | MQTT discovery (like the Wemos) **plus** direct control of Home Assistant over its REST API with a long-lived token | MQTT discovery: the clock as a device in Home Assistant, values and weather in from MQTT topics |
| **Flashing** | [web flasher](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/) over USB, then updates over WiFi | [web flasher](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/) over USB, then updates over WiFi |
| **Hardware** | ready-made board, USB power, nothing to solder | panels, level shifter and carrier board to build (see [Hardware](#hardware)) |

A WiFi-connected LED matrix clock for the **Wemos D1 mini (ESP8266)** with two **Sure Electronics 2416** (HT1632C, 48x16) panels. It is a port and large extension of **Nick Hall's Pong Clock v5.1** (originally for an Arduino Nano), with a captive WiFi portal, NTP time, a web interface, over-the-air updates and Home Assistant integration over MQTT.

![All display modes](docs/images/overview.png)

*The pictures above are rendered from the firmware in a simulator (amber LEDs), not photographs.*

[Nederlandse versie: README.nl.md](README.nl.md)

## Features

- **18 display modes plus a setup menu:** Normal, Pong, Digits, Words (Dutch word clock), Slide, Jumble, Invader, Matrix, Domino, Pac-Man, Snake, Christmas, MQTT values, Weather, Life, Lava, Tetris and Analog, on all boards. A random mode can switch automatically. See [Display modes](#display-modes).
- **WiFi setup via captive portal** (WiFiManager): no WiFi credentials in the code.
- **Time via NTP** with all time zones (142 choices, tzdata 2026.6) and automatic summer/winter time; optional DS3231 as a backup.
- **Web interface** at `http://pongklok.local` (user `admin`, password = your portal password): settings, messages, special days, timer, backup/restore and **firmware update over WiFi**.
- **Home Assistant via MQTT** with automatic discovery: mode, brightness, messages, timer, special days, weather source and more.
- **Messages** with four border styles and animated icons (`{bell}`, `{heart}`, `{mail}` ... see `docs/images/notification-icons.png`).
- **Special days** (up to 20 dates with their own text), a **timer**, a **sleep mode** (off, dimmed or small clock), and a **New Year** show with fireworks and scrolling text.
- **Weather mode:** icon, clock and temperature. Source is your own Home Assistant/MQTT topics or the internet (wttr.in).
- **Life** (Conway's Game of Life) and **Lava** (lava lamp) modes with the time always readable.
- **Tetris:** a self-playing Tetris field in a frame next to the time. Every minute is one game that ends like the real thing: the stack reaches the top just before the minute changes (game over, the field flashes), then the new time appears and a new game starts.
- **Analog** (*Analoog*): a round clock face with hour and minute hands, next to the abbreviated day and the date. A digital clock alongside can be switched on or off in the web interface or in Home Assistant. On every board the face is 15 x 15 LEDs inside the 48x16 Sure panel; on the CYD and T-Deck that is the emulated panel, with the same frame and title as in the other modes.
- Settings are stored in EEPROM; fully offline-capable apart from time and weather.

## Display modes

All modes run on **every board** (Wemos, CYD and T-Deck). On the CYD and T-Deck the screen draws the same 48x16 LEDs (in the LED colour you choose), so a mode looks the same as on the Wemos panels. Choose a mode on the web page (Klok), in Home Assistant (`select.<clock_name>_modus`) or with button A (mode menu). The random mode switches between the modes you tick.

| Mode (Dutch name) | What it shows | Boards | Picture |
|---|---|---|---|
| Normal (*Normaal*) | hh:mm:ss in large digits, day and date below | all | [normaal](docs/images/modes/normaal.png) |
| Pong (*Pong*) | two bats play pong, the score is the time; a bat misses at the end of each minute | all | [pong](docs/images/modes/pong.png) |
| Digits (*Cijfers*) | the time in big 10x14 digits with a blinking colon | all | [cijfers](docs/images/modes/cijfers.png) |
| Words (*Woorden*) | Dutch word clock ("tien over half vijf"), up to 3 lines | all | [woorden](docs/images/modes/woorden.png) |
| Slide (*Schuif*) | like Normal, digits slide in when they change | all | [schuif](docs/images/modes/schuif.png) |
| Jumble (*Hussel*) | time and date, random letters shuffle into place at each change | all | [hussel](docs/images/modes/hussel.png) |
| Invader (*Invader*) | time at the top, the three classic space invaders walk along the bottom | all | [invader](docs/images/modes/invader.png) |
| Matrix (*Matrix*) | short intro with Matrix characters, then digital rain from which the time decodes | all | [matrix](docs/images/modes/matrix.png) |
| Domino (*Domino*) | three domino tiles: hour (1-12), tens of minutes and minutes | all | [domino](docs/images/modes/domino.png) |
| Pac-Man (*Pac-Man*) | small clock in a maze; Pac-Man eats the old time before each minute, on the hour he meets a ghost | all | [pacman](docs/images/modes/pacman.png) |
| Snake (*Snake*) | a snake hunts apples around the clock and crashes into itself just before the new minute | all | [snake](docs/images/modes/snake.png) |
| Christmas (*Kerst*) | Christmas tree with lights, small clock, falling snow that piles up and melts | all | [kerst](docs/images/modes/kerst.png) |
| MQTT values (*MQTT*) | small clock plus up to 4 values sent from Home Assistant over MQTT (label + value) | all | |
| Weather (*Weer*) | animated weather icon, clock and temperature, from Home Assistant/MQTT or wttr.in | all | [weer](docs/images/modes/weer.png) |
| Life (*Life*) | Conway's Game of Life over the whole display, time always readable on top | all | [life](docs/images/modes/life.png) |
| Lava (*Lava*) | lava lamp with four blobs that merge and split, time on top | all | [lava](docs/images/modes/lava.png) |
| Tetris (*Tetris*) | self-playing Tetris next to the time; each minute is one game that ends in game over | all | [tetris](docs/images/modes/tetris.png) |
| Analog (*Analoog*, v15.97) | round clock face with hour and minute hands, day and date beside it; digital clock optional (web or `switch.<clock_name>_analoog_met_digitale_klok`). 15x15 LEDs in the Sure panel, on every board | all | [Wemos](docs/images/modes/analoog.png), [with digital clock](docs/images/modes/analoog-digitaal.png), [CYD](docs/images/modes/analoog-cyd.png) |
| Setup (*Setup*) | setup menu on the clock itself: random mode, 12/24 h, time, brightness, summer time, WiFi, sleep, IP address and blinking | all | |

<p>
<img src="docs/images/modes/analoog.png" width="48%" alt="Analog mode"> <img src="docs/images/modes/analoog-digitaal.png" width="48%" alt="Analog mode with digital clock">
</p>
<img src="docs/images/modes/analoog-cyd.png" width="97%" alt="Analog mode on the CYD: the same 48x16 Sure panel with frame and title, without and with digital clock">

*The pictures above are rendered from the firmware in a simulator (amber LEDs), not photographs. The CYD picture (bottom) is a simulation of the CYD screen (thin frame, title *Retro Games Clock*), also not a photograph.*

## Web interface

Open `http://pongklok.local` (or the IP address). Everything can be set here; the pages below are rendered from the firmware's own web page (Dutch interface, example data).

| Tab | Contents |
|---|---|
| **Klok** (Clock) | mode, brightness, 12/24 h, random mode, New Year show, timer, sleep mode |
| **Meldingen** (Messages) | send a message with border style and icons, special days |
| **Tijd** (Time) | NTP status, time zone, NTP server, set the time by hand |
| **Systeem** (System) | status, clock name, Home Assistant (MQTT), MQTT value mode, weather mode, password and WiFi, backup, firmware update |

<p>
<img src="docs/images/web/klok.png" width="48%"> <img src="docs/images/web/meldingen.png" width="48%">
</p>
<p>
<img src="docs/images/web/tijd.png" width="48%"> <img src="docs/images/web/systeem-2.png" width="48%">
</p>

The first half of the System tab (status, clock name, MQTT and MQTT value mode) is in [`docs/images/web/systeem-1.png`](docs/images/web/systeem-1.png).

## Hardware

| Part | Notes |
|---|---|
| Wemos D1 mini (ESP8266) | any D1 mini with the standard pinout |
| 2 x Sure Electronics 2416 (HT1632C) LED panels | 48x16 pixels in total, daisy-chained |
| 74AHCT125 level shifter | ESP8266 is 3.3 V, the panels want 5 V on DATA/WR/CS |
| 2 buttons, optional DS3231 RTC | A = D3, B = D4 |
| 5 V supply (USB-C/PD module) with PTC fuse | panels run on 5 V |

Pin connections:

| D1 mini | Function |
|---|---|
| D5 | WR |
| D7 | DATA |
| D6 | CS1 |
| D0 | CS2 |
| D3 / D4 | button A / B to GND |
| D2 / D1 | SDA / SCL (optional DS3231) |

A through-hole carrier board (72 x 60 mm, 2 layers) with level shifter, fuse and TVS diode is in [`hardware/pcb`](hardware/pcb); see [`hardware/README.md`](hardware/README.md) for the bill of materials. A small panel test sketch is in [`tools/panel_test`](tools/panel_test). Four boards have been built from these files and all four work.

<img src="hardware/pcb/pcb-voorkant.png" width="49%"> <img src="hardware/pcb/pcb-achterkant.png" width="49%">

*Carrier board, front (left) and back (right).*

## Flashing and updating

No Arduino IDE needed: flash the first time over USB with the web flasher, then update over WiFi.

1. **First time: [web flasher](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/)** in **Chrome or Edge** on a computer, USB data cable. Click *Bord aansluiten en flashen*, pick the port, choose *Install Pong Klok* and enable *Erase device*. The board is detected: an ESP32 gets the CYD build, an ESP32-S3 the T-Deck build, an ESP8266 the Wemos build. Then power-cycle once and set up WiFi through **PongClock-Setup**.
2. **Later: update over WiFi.** Download the file for your board from the **[latest release](https://github.com/MrBreaker666/ESP8266_ESP32CYD_PongClock/releases/latest)** and choose it in the web interface under *Systeem > Firmware bijwerken*:

| File | Board | Use |
|---|---|---|
| `pongclock_cyd_vX.bin` | CYD | update over WiFi |
| `pongclock_wemos_vX.bin` | Wemos D1 mini | update over WiFi, also USB (offset 0x0) |
| `pongclock_cyd_volledig_vX.bin` | CYD | USB only: bootloader + partition table + firmware (offset 0x0). **Not** for WiFi updates. |
| `pongclock_tdeck_vX.bin` | T-Deck | update over WiFi, but not while the clock runs under Launcher |
| `pongclock_tdeck_volledig_vX.bin` | T-Deck | for **Launcher** (SD card > Install) and USB (offset 0x0). **Not** for WiFi updates. |

`vX` is the version number, e.g. `pongclock_cyd_v16.0.bin`. After v15.100 the numbering continued at v16.0 (then v16.1, v16.2, ...); that was only a renumbering. From now on x.99 is always followed by (x+1).0, so v16.99 is followed by v17.0.

GitHub Actions rebuilds both boards on every change to `main` ([workflow](.github/workflows/firmware.yml)), so the web flasher and the latest release always hold the newest version.

### Building it yourself

Only needed if you change the code. Arduino IDE with **WiFiManager 2.0.17** (tzapu) and **PubSubClient 2.8**, plus:
- **Wemos:** ESP8266 core **3.1.2**, board *LOLIN(WEMOS) D1 R2 & mini*.
- **CYD:** esp32 core **2.0.17** (not 3.x), board *ESP32 Dev Module*, Partition Scheme *Minimal SPIFFS (1.9MB APP with OTA)*, libraries **TFT_eSPI 2.5.43** and **XPT2046_Touchscreen 1.4**, and [`hardware/cyd/User_Setup.h`](hardware/cyd/User_Setup.h) copied over TFT_eSPI's own `User_Setup.h`.
- **T-Deck:** as the CYD, but board *ESP32S3 Dev Module* with the settings in [hardware/tdeck/LEESMIJ.md](hardware/tdeck/LEESMIJ.md) (Dutch).

Open `firmware/pongclock_esp8266/pongclock_esp8266.ino` (the folder name must match the sketch name) and upload over USB; **power-cycle once after the first USB flash** before using web updates. Your own .bin for a WiFi update: *Sketch > Export Compiled Binary*, or [`tools/maak_bin.bat`](tools/maak_bin.bat) / [`maak_bin.sh`](tools/maak_bin.sh). Optional: `-DWM_NODEBUG` drops the WiFiManager debug text (about 10 kB less flash).

## T-Deck version (LilyGO T-Deck / T-Deck Plus, v15.93)

Since v15.93 the same sketch also builds for the **LilyGO T-Deck** (ESP32-S3, 2.8" capacitive touch screen, keyboard and trackball). It uses the CYD code, so everything below about the CYD (Home Assistant screen, gestures, calibration) applies too. Extra: keys **A**/**B** = button A/B, **H** = Home Assistant screen, trackball left/right = A/B, click = BOOT button. Default name *Pong T-Deck*, `pongtdeck.local`, MQTT prefix `pongtdeck_`. With **Launcher**, install `pongclock_tdeck_volledig_vX.bin` from the SD card. Details, build settings and assumptions: [hardware/tdeck/LEESMIJ.md](hardware/tdeck/LEESMIJ.md) (Dutch).

**Tested on real hardware** on a T-Deck: v15.93 works. Whether that was a regular T-Deck or a Plus is not confirmed, so the touch direction of the regular T-Deck versus the Plus is still an assumption.

## CYD version (ESP32-2432S028R)

The same firmware also runs on the "Cheap Yellow Display" (2.8 inch TFT with resistive touch). Flash it with the [web flasher](#flashing-and-updating).

On the CYD the screen draws the 48x16 LEDs; a short touch on the left half is button A, on the right half button B (counted on release); a long touch (0.8 s) opens the Home Assistant screen; holding the BOOT button runs the brightness from low to high with a level bar, like *Licht* in the setup menu, and releasing it keeps that level (on the start screen it still counts as A+B, factory reset). Extra CYD-only settings under Klok > Weergave: a frame around the clock, your own text above it (default *Retro Games Clock*; since v15.95 also settable in Home Assistant as `text.<clock_name>_tekst_boven_de_klok`), and the LED colour. Default name *Pong CYD*, address `pongcyd.local`, MQTT prefix `pongcyd_` + chip id (the Wemos keeps `pongklok_`). Since v15.69; when updating from an older version the CYD shows up in Home Assistant as a new device, and you remove the old one yourself. The differences live in `platform.h`, `cyd_display.h` and `config.h`.

**Home Assistant control on the CYD (v15.70):** a long touch on the screen (0.8 s; since v15.72, before that the BOOT button) switches from the clock to a touch screen with your Home Assistant dashboards (lights, switches, thermostat, covers, scenes, alarm, media, sensors, weather). Set it up on the clock's web page under *Systeem > Home Assistant-scherm*: Home Assistant URL, a long-lived access token, and the pages (the button *Dashboards ophalen* reads your dashboards through the browser). Since v15.88 every entity type is shown (a tap on a tile without an action, or a long press, opens an info screen), and *Dashboards ophalen* fetches all dashboards (including the default Overview and hidden ones, per view) plus all entities per area, with checkboxes per page, tile and button row to choose what goes on the CYD. A table of supported entity types is in [README.nl.md](README.nl.md). Camera images cannot be shown. The firmware has been tested on real hardware (Wemos and CYD since v15.90, the T-Deck since v15.93; v15.93 on all three). See [README.nl.md](README.nl.md) and the [changelog](CHANGELOG.md).

![Home Assistant screen on the CYD](docs/images/ha-scherm.png)

**Making a .bin without opening the IDE:** [`tools/maak_bin.bat`](tools/maak_bin.bat) (Windows) or [`tools/maak_bin.sh`](tools/maak_bin.sh) (Linux) builds a `.bin` for the web update straight from the GitHub zip. See [tools/README.md](tools/README.md) (Dutch).

## First start

1. At the start screen: **A** = setup menu, **B** = erase WiFi, **A+B (3 s)** = factory reset.
2. With no stored WiFi the clock opens the network **PongClock-Setup**. Connect (phone or laptop), open `http://192.168.4.1`, pick your network and save.
3. Open `http://pongklok.local`. On a new clock there is no portal password yet: the page asks you to choose one (8-63 characters), and from then on you log in as `admin`.

> **Known issue:** on some units the extra fields in the captive portal (time zone, NTP, 12/24 h, brightness, portal password) do not show after a factory reset, probably because the page is too large for the free memory. The WiFi part always works, and the web interface lets you choose the password and all other settings.

## Home Assistant

Enter the MQTT broker on the web page. The clock announces itself with MQTT discovery, using a device name from the clock's own name (default *Pong Klok*, address `pongklok.local`). The full list of entities and automation examples is in [CHANGELOG.md](CHANGELOG.md) (section *Home Assistant* and the notes for v13 and v14). Since v15.94 the firmware version is also a sensor *Firmware* (`sensor.<clock_name>_firmware`) in Home Assistant, so you can put it on a dashboard.

<img src="docs/images/ha-apparaat.png" width="384" alt="The clock as a device in Home Assistant"> <img src="docs/images/ha-apparaten-overzicht.png" width="487" alt="Three clocks side by side in Home Assistant">

*Left: part of the clock's device page in Home Assistant (clock named "Pong Klok woonkamer rood"). Right: all entities of three clocks side by side.*

## Source layout

```
firmware/pongclock_esp8266/   Arduino sketch (.ino files are concatenated: main file first, then alphabetical)
hardware/pcb/                 carrier board: generator script, preview, Gerbers
hardware/cyd/                 TFT_eSPI User_Setup.h for the CYD and the T-Deck
hardware/tdeck/               notes for the LilyGO T-Deck (Launcher, building, assumptions)
tools/maak_bin.bat, .sh      build a .bin for the web update from the GitHub zip
flasher/                      web flasher page (GitHub Pages)
tools/bouw_flasher.sh         builds all boards + web flasher (used by the workflow)
tools/panel_test/             stand-alone panel wiring test
docs/images/                  screenshots rendered from the firmware
CHANGELOG.md                  full history (Dutch)
```

## Credits and license

- Based on **Pong Clock v5.1 by Nick Hall** (https://123led.wordpress.com/), released under the GPL, with the lower case font by Richard Shipman as included in his release notes.
- Libraries: WiFiManager (tzapu), PubSubClient (Nick O'Leary).
- ESP8266 port and extensions by Gerard, built together with Claude (Anthropic).

Nick Hall's original states "Distributed under the terms of the GPL" without naming a version. This repository is distributed under the **GNU General Public License v3** (see [LICENSE](LICENSE)). If you share a modified version, keep it under the GPL and credit Nick Hall.
