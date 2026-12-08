# maak_bin.bat: van de GitHub-zip naar een .bin

Met `maak_bin.bat` maak je in één keer een firmwarebestand (.bin) uit de zip van deze branch. Dat bestand
upload je daarna in de webinterface van de klok. Het script gebruikt het bouwprogramma (`arduino-cli.exe`) dat
al in de Arduino IDE zit. Je hoeft dus niets extra te installeren.

Het werkt alleen op Windows.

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

1. Download deze branch van GitHub via **Code > Download ZIP**. Je krijgt dan `ESP8266_PongClock-cyd.zip`.
2. **Sleep de zip op `maak_bin.bat`.** Je kunt `maak_bin.bat` ook dubbelklikken, dan pakt het script de
   nieuwste `ESP8266_PongClock*.zip` uit je map Downloads.
3. Het script zoekt `arduino-cli.exe` en laat zien welke borden geïnstalleerd zijn.
4. Kies:
   - **1** = CYD
   - **2** = Wemos
   - **3** = allebei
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
