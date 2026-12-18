# maak_bin.bat / maak_bin.sh: van de GitHub-zip naar een .bin

> **Meestal niet nodig.** De nieuwste .bin voor beide borden staat al kant-en-klaar bij de
> [laatste release](https://github.com/MrBreaker666/ESP8266_ESP32CYD_PongClock/releases/latest), en de eerste keer flash je met de
> [webflasher](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/). Deze scripts zijn alleen voor als je zelf iets in de code verandert.

Met `maak_bin.bat` maak je in één keer een firmwarebestand (.bin) uit de zip van GitHub. Dat bestand
upload je daarna in de webinterface van de klok. Het script gebruikt het bouwprogramma (`arduino-cli.exe`) dat
al in de Arduino IDE zit. Je hoeft dus niets extra te installeren.

`maak_bin.bat` is voor Windows. Voor Linux (bijvoorbeeld Linux Mint) is er `maak_bin.sh`, zie [Linux](#linux) onderaan.

## Eenmalig: de Arduino IDE klaarzetten

Het script bouwt met precies dezelfde borden en bibliotheken als je Arduino IDE. Werkt bouwen in de IDE, dan
werkt het script ook. Loop deze lijst één keer na.

**Borden** (Tools > Board > Boards Manager)

| Voor | Pakket | Versie |
|---|---|---|
| CYD | **esp32** van Espressif | **2.0.17**, geen 3.x |
| Wemos | **esp8266** van ESP8266 Community | 3.1.2 |

Staat esp32 niet in de lijst, zet dan eerst deze link bij **Bestand > Voorkeuren > Additional boards manager URLs**:
`https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`

Voor esp8266 is dat:
`https://arduino.esp8266.com/stable/package_esp8266com_index.json`

**Bibliotheken** (Tools > Manage Libraries)

| Bibliotheek | Van | Versie | Nodig voor |
|---|---|---|---|
| WiFiManager | tzapu | 2.0.17 | beide |
| PubSubClient | Nick O'Leary | 2.8 | beide |
| TFT_eSPI | Bodmer | 2.5.43 | CYD |
| XPT2046_Touchscreen | Paul Stoffregen | 1.4 | CYD |

**Scherminstellingen voor de CYD**

Kopieer [`hardware/cyd/User_Setup.h`](../hardware/cyd/User_Setup.h) over
`Documenten\Arduino\libraries\TFT_eSPI\User_Setup.h` heen. Na een update van TFT_eSPI moet je dit opnieuw doen,
anders blijft het scherm wit of zwart.

Het script kiest zelf het juiste board en de juiste partitie. Dat hoef je dus niet in de IDE in te stellen:

| Keuze | Board | Partitie |
|---|---|---|
| CYD | ESP32 Dev Module (`esp32:esp32:esp32`) | Minimal SPIFFS (1.9MB APP with OTA) |
| Wemos | LOLIN(WEMOS) D1 R2 & mini (`esp8266:esp8266:d1_mini`) | standaard |

Let op: de CYD moet de eerste keer via USB geflasht zijn met dezelfde partitie, Minimal SPIFFS. Anders past een
update via de webinterface niet.

## Gebruik

1. Download de code van GitHub via **Code > Download ZIP**. Je krijgt dan `ESP8266_ESP32CYD_PongClock-main.zip` (of
   `ESP8266_ESP32CYD_PongClock-cyd.zip` als je de branch cyd downloadt).
2. **Sleep de zip op `maak_bin.bat`.** Je kunt `maak_bin.bat` ook dubbelklikken, dan pakt het script de
   nieuwste `*PongClock*.zip` uit je map Downloads.
3. Het script zoekt `arduino-cli.exe` en laat zien welke borden geïnstalleerd zijn.
4. Kies:
   - **1** = CYD
   - **2** = Wemos
   - **3** = CYD en Wemos
   - **4** = LilyGO T-Deck (maakt ook `pongclock_tdeck_volledig_vX.bin` voor Launcher, zie [hardware/tdeck/LEESMIJ.md](../hardware/tdeck/LEESMIJ.md))
5. Wacht een paar minuten. Daarna staat naast de zip bijvoorbeeld `pongclock_cyd_v15.63.bin` of
   `pongclock_wemos_v15.63.bin`.
6. Open de webinterface van de klok, ga naar **Systeem > Firmware bijwerken**, kies de .bin en druk op
   **Update**. Een balk laat de voortgang zien en daarna herstart de klok.

Upload de juiste .bin naar de juiste klok: de CYD-bin hoort op de CYD, de Wemos-bin op de Wemos.
Vanaf v15.65 controleert de klok dat zelf. Een .bin voor het andere board, of een `merged`- of
`bootloader`-bestand, wordt geweigerd met een melding, en de oude firmware blijft staan. Lijkt de bestandsnaam
op die van het andere board (`cyd` of `wemos` in de naam), dan waarschuwt de webpagina al vóór het versturen.

## Waar zoekt het script de Arduino IDE?

Het script zoekt `arduino-cli.exe` in deze volgorde:

1. het pad dat het de vorige keer vond (staat in `maak_bin_pad.txt` naast het script)
2. de gewone installatie: `%LOCALAPPDATA%\Programs\Arduino IDE\…` of `C:\Program Files\Arduino IDE\…`
3. de map van het script, je Bureaublad, Documenten, Downloads en `C:\Arduino`
4. als het dan nog niets vindt, vraagt het om de map van je Arduino IDE. Daar plak je bijvoorbeeld
   `D:\arduino-ide_2.3.11_Windows_64bit`.

**Portable of zip-versie van de IDE:** zet het script desnoods in de map van de IDE, of geef het pad op als het
script erom vraagt. Staat er een map `portable` naast de IDE, dan haalt het script de borden en bibliotheken
daaruit. Anders gebruikt het dezelfde plekken als de gewone IDE (`%LOCALAPPDATA%\Arduino15` en
`Documenten\Arduino`).

## Als het niet lukt

- Het venster blijft open tot je een toets indrukt. Lees de melding.
- Alles staat in **`maak_bin_log.txt`** naast het script. Bij een bouwfout zie je de laatste 25 regels daarvan
  al in het venster.
- **"ziet geen esp32-core"** of **"Platform not installed"**: installeer de borden zoals hierboven. Gebruik je
  een portable IDE, kijk dan of het script de goede map gebruikt (zie de regel "Portable map").
- **"No such file or directory" bij `TFT_eSPI.h` of `XPT2046_Touchscreen.h`**: de bibliotheek ontbreekt.
- **Windows blokkeert het script:** klik met rechts op `maak_bin.bat` en kies **Eigenschappen**. Vink
  **Blokkering opheffen** aan en klik op OK.
- **Verkeerde IDE gevonden:** verwijder `maak_bin_pad.txt` en start opnieuw.
- **Werkt het in de Arduino IDE ook niet?** Dan zit het probleem in de code of de instellingen, niet in het
  script.

## Linux

`maak_bin.sh` doet hetzelfde als `maak_bin.bat`: dezelfde borden, partitie, bibliotheken en bestandsnamen
(`pongclock_cyd_v15.68.bin`, `pongclock_wemos_v15.68.bin`).

**Eenmalig**

- Arduino IDE 2 voor Linux (AppImage of zip), of een losse `arduino-cli`.
- Python 3 met de module **pyserial** (de esp32-core gebruikt die tijdens het bouwen). Python 3 staat standaard op
  Linux Mint, pyserial niet. Ontbreekt het, dan biedt het script aan `sudo apt install python3-serial` te draaien.
  Zelf doen kan ook. Zonder pyserial stopt het bouwen met `ModuleNotFoundError: No module named 'serial'`.

Borden, bibliotheken en `User_Setup.h` hoef je niet zelf te installeren. Ontbreekt er iets, dan laat het script
zien wat, en vraagt het of het dat mag installeren (Enter = ja):

- het bord **esp32 2.0.17** (precies deze versie; staat er een 3.x, dan wordt die vervangen) en/of **esp8266 3.1.2**,
  met de juiste Boards Manager-links
- de bibliotheken uit de tabel hierboven, in die versies
- `hardware/cyd/User_Setup.h` naar `~/Arduino/libraries/TFT_eSPI/`. Het oude bestand blijft bewaard als
  `User_Setup.h.orig`.

Het downloaden van het esp32-bord is een paar honderd MB en duurt even. De Arduino IDE ziet daarna dezelfde
borden en bibliotheken.

**Gebruik**

```bash
cd ~/Downloads
unzip -j ESP8266_ESP32CYD_PongClock-main.zip '*/tools/maak_bin.sh'   # alleen het script uit de zip halen
bash maak_bin.sh ESP8266_ESP32CYD_PongClock-main.zip
```

Zonder zip pakt het script de nieuwste `*PongClock*.zip` uit `~/Downloads`. Kies daarna 1, 2, 3 of 4 (4 = T-Deck). Je
kunt de keuze ook meegeven: `bash maak_bin.sh ESP8266_ESP32CYD_PongClock-main.zip 3`.

Het script zoekt `arduino-cli` in deze volgorde:

1. het pad van de vorige keer (`maak_bin_pad.txt` naast het script)
2. een losse `arduino-cli` in je PATH, `~/.local/bin` of `~/bin`
3. een Arduino IDE die nu open is (een AppImage is dan gekoppeld onder `/tmp/.mount_…`)
4. de map van het script, `~/Applications`, `~/Downloads`, Bureaublad, Documenten, `~/arduino` en `/opt`.
   Vindt het daar een `arduino-ide…AppImage`, dan haalt het `arduino-cli` er eenmalig uit naar
   `~/.cache/pongclock/`.
5. anders vraagt het om de map van de IDE, of het pad van de AppImage

Borden en bibliotheken komen uit dezelfde plekken als bij de IDE: `~/.arduino15` en `~/Arduino`, met de
instellingen uit `~/.arduinoIDE/arduino-cli.yaml`. Het verslag staat in `maak_bin_log.txt` naast het script.

**USB-poort (alleen nodig voor flashen via de kabel)**

De webupdate heeft geen USB nodig. Wil je via de kabel flashen (de eerste keer, of als de klok niet meer
opstart), dan moet je gebruiker de seriële poort mogen gebruiken:

```bash
sudo usermod -aG dialout $USER
```

Log daarna uit en weer in. De CYD en de Wemos verschijnen meestal als `/dev/ttyUSB0`. Zie je de poort kort en
verdwijnt hij weer, dan pakt het programma `brltty` (voor brailleleesregels) de CH340-chip af. Heb je geen
brailleleesregel, haal het dan weg: `sudo apt remove brltty`.

**Flashen met esptool (optioneel)**

Flashen via de Arduino IDE is het makkelijkst. Met esptool kan het ook. Het zit al in de borden van de IDE, of
installeer het met `pipx install esptool`. In nieuwere versies heet het commando `esptool` in plaats van `esptool.py`.

```bash
# CYD: alleen de app; de partitie moet al Minimal SPIFFS zijn (een keer via de IDE geflasht)
esptool.py --chip esp32 --port /dev/ttyUSB0 --baud 921600 write_flash 0x10000 pongclock_cyd_v15.68.bin
# Wemos
esptool.py --chip esp8266 --port /dev/ttyUSB0 --baud 460800 write_flash 0x0 pongclock_wemos_v15.68.bin
```

Lukt het verbinden met de CYD niet, houd dan BOOT ingedrukt, druk kort op RST en laat BOOT los.
