# Pong Klok voor ESP8266 (Wemos D1 mini) en ESP32 (CYD)

> **Eén versie voor twee borden.** Dezelfde sketch werkt op de **Wemos D1 mini (ESP8266)** met twee LED-panelen en op de **ESP32-2432S028R "Cheap Yellow Display" (CYD)** met een 2,8" touchscherm. Flashen gaat zonder Arduino IDE met de **[webflasher](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/)**; die herkent zelf welk bord je aansluit. Zie [Flashen en bijwerken](#flashen-en-bijwerken) en [CYD-versie](#cyd-versie-esp32-2432s028r).

Een LED-matrixklok met WiFi voor de **Wemos D1 mini (ESP8266)** en twee **Sure Electronics 2416**-panelen (HT1632C, 48x16). Het is een port en forse uitbreiding van de **Pong Clock v5.1 van Nick Hall** (oorspronkelijk voor een Arduino Nano), met een WiFi-portal, NTP-tijd, een webinterface, updates via WiFi en koppeling met Home Assistant via MQTT.

![Alle weergavemodi](docs/images/overview.png)

*De plaatjes hierboven zijn uit de firmware gerenderd in een simulator (amberkleurige leds), geen foto's.*

[English version: README.md](README.md)

## Functies

- **18 weergavemodi plus een setupmenu:** Normaal, Pong, Cijfers, Woorden (woordklok), Schuif, Hussel (jumble), Invader, Matrix, Domino, Pac-Man, Snake, Kerst, MQTT-waarden, Weer, Life, Lava, Tetris en Analoog, op alle borden. Een willekeurige stand kan automatisch wisselen. Zie [Weergavemodi](#weergavemodi).
- **WiFi instellen via een portal** (WiFiManager): geen WiFi-gegevens in de code.
- **Tijd via NTP** met alle tijdzones (142 keuzes, tzdata 2026.6) en automatisch zomer-/wintertijd; een DS3231 kan als reserve dienen.
- **Webinterface** op `http://pongklok.local` (gebruiker `admin`, wachtwoord = je portalwachtwoord): instellingen, meldingen, speciale dagen, timer, back-up en **firmware bijwerken via WiFi**.
- **Home Assistant via MQTT** met automatische aanmelding: modus, helderheid, meldingen, timer, speciale dagen, weerbron en meer.
- **Meldingen** met vier randstijlen en bewegende icoontjes (`{bel}`, `{hart}`, `{mail}` ... zie `docs/images/notification-icons.png`).
- **Speciale dagen** (tot 20 datums met eigen tekst), een **timer**, een **slaapstand** (uit, gedimd of kleine klok) en een **Nieuwjaar**-show met vuurwerk en lopende tekst.
- **Weer-modus:** icoon, klok en temperatuur. Bron: je eigen Home Assistant/MQTT-topics of het internet (wttr.in).
- **Life** (Game of Life) en **Lava** (lavalamp), waarbij de tijd leesbaar blijft.
- **Tetris:** een zelfspelend Tetris-veld in een kader naast de tijd. Elke minuut is een spel dat op de echte manier eindigt: vlak voor de minuutwissel haalt de stapel de bovenkant (game over, het veld knippert), daarna verschijnt de nieuwe tijd en begint een nieuw spel.
- **Analoog:** een ronde wijzerplaat met uur- en minuutwijzer, met daarnaast de afkorting van de dag en de datum. Een digitale klok erbij zet je aan of uit op de webpagina of in Home Assistant. Op elk bord is de wijzerplaat 15 x 15 LED's in het 48x16 Sure-paneel; op de CYD en T-Deck is dat het nagebootste paneel, met dezelfde lijst en titel als bij de andere modi.
- Instellingen staan in EEPROM; werkt zonder internet, behalve tijd en weer.

## Weergavemodi

Alle modi werken op **elk bord** (Wemos, CYD en T-Deck). Op de CYD en T-Deck tekent het scherm dezelfde 48x16 LED's (in de LED-kleur die je kiest), dus een modus ziet er hetzelfde uit als op de Wemos-panelen. Kies een modus op de webpagina (Klok), in Home Assistant (`select.<kloknaam>_modus`) of met knop A (modusmenu). De random-stand wisselt tussen de modi die je aanvinkt.

| Modus | Wat je ziet | Borden | Plaatje |
|---|---|---|---|
| Normaal | uu:mm:ss in grote cijfers, dag en datum eronder | alle | [normaal](docs/images/modes/normaal.png) |
| Pong | twee batjes spelen pong, de stand is de tijd; aan het eind van elke minuut mist een batje | alle | [pong](docs/images/modes/pong.png) |
| Cijfers | de tijd in grote cijfers (10x14) met knipperende dubbele punt | alle | [cijfers](docs/images/modes/cijfers.png) |
| Woorden | woordklok ("tien over half vijf"), maximaal 3 regels | alle | [woorden](docs/images/modes/woorden.png) |
| Schuif | als Normaal, maar cijfers schuiven erin als ze veranderen | alle | [schuif](docs/images/modes/schuif.png) |
| Hussel | tijd en datum, bij elke wissel husselen willekeurige letters op hun plek | alle | [hussel](docs/images/modes/hussel.png) |
| Invader | tijd bovenin, onderin lopen de drie klassieke space invaders | alle | [invader](docs/images/modes/invader.png) |
| Matrix | korte intro met Matrix-tekens, daarna digitale regen waaruit de tijd zich ontcijfert | alle | [matrix](docs/images/modes/matrix.png) |
| Domino | drie dominostenen: uur (1-12), tientallen minuten en minuten | alle | [domino](docs/images/modes/domino.png) |
| Pac-Man | kleine klok in een doolhof; Pac-Man eet voor elke minuut de oude tijd op, op het hele uur komt er een spookje | alle | [pacman](docs/images/modes/pacman.png) |
| Snake | een slang zoekt appeltjes rond de klok en botst vlak voor de nieuwe minuut op zichzelf | alle | [snake](docs/images/modes/snake.png) |
| Kerst | kerstboom met lichtjes, kleine klok, vallende sneeuw die blijft liggen en wegsmelt | alle | [kerst](docs/images/modes/kerst.png) |
| MQTT | kleine klok plus tot 4 waarden die Home Assistant via MQTT instuurt (label + waarde) | alle | |
| Weer | bewegend weericoontje, klok en temperatuur, uit Home Assistant/MQTT of wttr.in | alle | [weer](docs/images/modes/weer.png) |
| Life | Game of Life over het hele scherm, de tijd blijft er leesbaar bovenop | alle | [life](docs/images/modes/life.png) |
| Lava | lavalamp met vier blobs die samensmelten en uiteenvallen, tijd erbovenop | alle | [lava](docs/images/modes/lava.png) |
| Tetris | zelfspelend Tetris naast de tijd; elke minuut is een spel dat eindigt in game over | alle | [tetris](docs/images/modes/tetris.png) |
| Analoog (v15.97) | ronde wijzerplaat met uur- en minuutwijzer, dag en datum ernaast; digitale klok erbij optioneel (webpagina of `switch.<kloknaam>_analoog_met_digitale_klok`). 15x15 LED's in het Sure-paneel, op elk bord | alle | [Wemos](docs/images/modes/analoog.png), [met digitale klok](docs/images/modes/analoog-digitaal.png), [CYD](docs/images/modes/analoog-cyd.png) |
| Setup | instelmenu op de klok zelf: random, 12/24 uur, tijd, helderheid, zomertijd, WiFi, slaap, adres en knipperen | alle | |

<p>
<img src="docs/images/modes/analoog.png" width="48%" alt="Modus Analoog"> <img src="docs/images/modes/analoog-digitaal.png" width="48%" alt="Modus Analoog met digitale klok">
</p>
<img src="docs/images/modes/analoog-cyd.png" width="97%" alt="Modus Analoog op de CYD: hetzelfde 48x16 Sure-paneel met lijst en titel, zonder en met digitale klok">

*De plaatjes hierboven zijn uit de firmware gerenderd in een simulator (amberkleurige leds), geen foto's. Het CYD-plaatje (onderaan) is een simulatie van het CYD-scherm (dunne lijst, titel *Retro Games Clock*), ook geen foto.*

## Webinterface

Open `http://pongklok.local` (of het IP-adres). Alles is hier in te stellen; de pagina's hieronder zijn gerenderd uit de eigen webpagina van de firmware (met voorbeeldgegevens).

| Tabblad | Inhoud |
|---|---|
| **Klok** | modus, helderheid, 12/24 uur, random, Nieuwjaarsshow, timer, slaapstand |
| **Meldingen** | melding versturen met randstijl en icoontjes, speciale dagen |
| **Tijd** | NTP-status, tijdzone, NTP-server, tijd met de hand instellen |
| **Systeem** | status, kloknaam, Home Assistant (MQTT), MQTT-waarden, weer-modus, wachtwoord en WiFi, back-up, firmware bijwerken |

<p>
<img src="docs/images/web/klok.png" width="48%"> <img src="docs/images/web/meldingen.png" width="48%">
</p>
<p>
<img src="docs/images/web/tijd.png" width="48%"> <img src="docs/images/web/systeem-2.png" width="48%">
</p>

De eerste helft van het tabblad Systeem (status, kloknaam, MQTT en MQTT-waarden) staat in [`docs/images/web/systeem-1.png`](docs/images/web/systeem-1.png).

## Hardware

| Onderdeel | Opmerking |
|---|---|
| Wemos D1 mini (ESP8266) | elke D1 mini met de standaard pinout |
| 2 x Sure Electronics 2416 (HT1632C) ledpaneel | samen 48x16 pixels, doorgelust |
| 74AHCT125 niveauomzetter | de ESP8266 is 3,3 V, de panelen willen 5 V op DATA/WR/CS |
| 2 knoppen, optioneel DS3231 | A = D3, B = D4 |
| 5 V-voeding (USB-C/PD-module) met PTC-zekering | de panelen werken op 5 V |

Aansluitingen:

| D1 mini | Functie |
|---|---|
| D5 | WR |
| D7 | DATA |
| D6 | CS1 |
| D0 | CS2 |
| D3 / D4 | knop A / B naar GND |
| D2 / D1 | SDA / SCL (optionele DS3231) |

Een draagprint (72 x 60 mm, 2 lagen, doorsteekcomponenten) met niveauomzetter, zekering en TVS-diode staat in [`hardware/pcb`](hardware/pcb); de onderdelenlijst staat in [`hardware/README.md`](hardware/README.md). Een kleine paneeltest staat in [`tools/panel_test`](tools/panel_test). Van deze bestanden zijn vier printen gebouwd en alle vier werken ze.

<img src="hardware/pcb/pcb-voorkant.png" width="49%"> <img src="hardware/pcb/pcb-achterkant.png" width="49%">

*Draagprint, voorkant (links) en achterkant (rechts).*

## Flashen en bijwerken

Je hebt geen Arduino IDE nodig: de eerste keer flash je via USB met de webflasher, daarna werk je bij via WiFi.

### 1. Eerste keer: webflasher (USB)

**[https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/](https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/)**

1. Open de link in **Chrome of Edge** op een pc of laptop (Firefox, Safari en telefoons kunnen het niet) en sluit het bord met een USB-datakabel aan.
2. Klik op **Bord aansluiten en flashen** en kies de poort (meestal *USB-SERIAL CH340* of *CP2102*). Het bord wordt vanzelf herkend: een ESP32 krijgt de CYD-versie, een ESP32-S3 de T-Deck-versie, een ESP8266 de Wemos-versie.
3. Kies **Install Pong Klok** en zet bij de eerste keer **Erase device** aan. Flashen duurt een minuut of twee.
4. Haal daarna eenmaal de stroom eraf en sluit het bord weer aan. Verbind met het WiFi-netwerk **PongClock-Setup** en stel je WiFi in (zie [Eerste keer starten](#eerste-keer-starten)).

Lukt verbinden niet: sluit de Arduino IDE (en andere seriële monitors), controleer de driver (CH340 of CP210x) en houd bij de CYD **BOOT** ingedrukt terwijl je kort op **RST** drukt. Op Linux: `sudo usermod -a -G dialout $USER` en opnieuw inloggen.

### 2. Daarna: bijwerken via WiFi

Download het bestand voor jouw bord van de **[laatste release](https://github.com/MrBreaker666/ESP8266_ESP32CYD_PongClock/releases/latest)** (of onderaan de webflasher-pagina) en kies het in de webinterface van de klok onder **Systeem > Firmware bijwerken**.

| Bestand | Bord | Waarvoor |
|---|---|---|
| `pongclock_cyd_vX.bin` | CYD | **update via WiFi** |
| `pongclock_wemos_vX.bin` | Wemos D1 mini | **update via WiFi**, en ook via USB (vanaf adres 0x0) |
| `pongclock_cyd_volledig_vX.bin` | CYD | alleen voor USB: bootloader, partitietabel en firmware in een bestand (vanaf adres 0x0). **Niet** voor de update via WiFi. |
| `pongclock_tdeck_vX.bin` | T-Deck | **update via WiFi**, maar niet als de klok onder Launcher draait |
| `pongclock_tdeck_volledig_vX.bin` | T-Deck | voor **Launcher** (SD-kaart > Install) en voor USB (vanaf adres 0x0). **Niet** voor de update via WiFi. |

`vX` is het versienummer, bijvoorbeeld `pongclock_cyd_v16.0.bin`. Na v15.100 gaat de nummering verder bij v16.0 (daarna v16.1, v16.2, ...); dat is alleen een hernummering. Vanaf nu volgt na x.99 altijd (x+1).0, dus na v16.99 komt v17.0.

De webflasher en de release bevatten altijd de nieuwste versie: bij elke wijziging op `main` bouwt GitHub de firmware voor beide borden zelf ([workflow](.github/workflows/firmware.yml)). Elke versie heeft een eigen release (bijv. `v16.0`); oudere versies vind je onder [Releases](https://github.com/MrBreaker666/ESP8266_ESP32CYD_PongClock/releases).

### 3. Zelf bouwen (alleen als je de code wilt aanpassen)

1. Installeer in de Arduino IDE de bibliotheken **WiFiManager 2.0.17** (tzapu) en **PubSubClient 2.8**, en per bord:
   - **Wemos:** ESP8266-core **3.1.2**, bord *LOLIN(WEMOS) D1 R2 & mini*.
   - **CYD:** esp32-core **2.0.17** (3.x werkt niet), bord *ESP32 Dev Module*, Partition Scheme *Minimal SPIFFS (1.9MB APP with OTA)*, de bibliotheken **TFT_eSPI** en **XPT2046_Touchscreen**, en [`hardware/cyd/User_Setup.h`](hardware/cyd/User_Setup.h) over de `User_Setup.h` van TFT_eSPI.
   - **T-Deck:** als de CYD, maar bord *ESP32S3 Dev Module* met de instellingen uit [hardware/tdeck/LEESMIJ.md](hardware/tdeck/LEESMIJ.md).
2. Open `firmware/pongclock_esp8266/pongclock_esp8266.ino` (de mapnaam moet gelijk blijven aan de sketchnaam) en upload via USB. **Haal na de eerste USB-flash eenmaal de stroom eraf** voordat je updates via de webpagina gebruikt.
3. Een eigen .bin voor de update via WiFi: *Sketch > Export Compiled Binary*, of sleep de zip van GitHub op [`tools/maak_bin.bat`](tools/maak_bin.bat) (Linux: [`tools/maak_bin.sh`](tools/maak_bin.sh), zie [tools/README.md](tools/README.md)).

Optioneel: `-DWM_NODEBUG` in de compileropties laat de debugteksten van WiFiManager weg (ruim 10 kB minder flash). Zonder USB-aansluiting op de Wemos kan het ook via TX/RX met een 3,3 V USB-seriële adapter: houd D3 (GPIO0) aan GND tijdens het opstarten en gebruik `esptool.py --baud 115200 write_flash 0x0 pongclock_wemos_vX.bin`.

## T-Deck-versie (LilyGO T-Deck / T-Deck Plus, v15.93)

Sinds v15.93 bouwt dezelfde sketch ook voor de **LilyGO T-Deck** (ESP32-S3, 2,8" scherm met capacitieve touch, toetsenbord en trackball). Hij gebruikt de CYD-code: alles wat hieronder over de CYD staat (Home Assistant-scherm, gebaren, kalibratie) geldt ook voor de T-Deck. Extra: toetsen **A**/**B** = knop A/B, **H** = Home Assistant-scherm, trackball links/rechts = A/B, klikken = BOOT-knop. Standaardnaam *Pong T-Deck*, `pongtdeck.local`, MQTT-voorvoegsel `pongtdeck_`. Met **Launcher** installeer je `pongclock_tdeck_volledig_vX.bin` vanaf de SD-kaart. Uitleg, bouwinstellingen en aannames: [hardware/tdeck/LEESMIJ.md](hardware/tdeck/LEESMIJ.md).

**Getest op echte hardware** op een T-Deck: v15.93 werkt. Of dat een gewone T-Deck of een Plus was, is niet bevestigd, dus de touchrichting van de gewone T-Deck tegenover de Plus blijft een aanname.

## CYD-versie (ESP32-2432S028R)

Dezelfde firmware werkt ook op het "Cheap Yellow Display" (2,8 inch TFT met touch). Flashen gaat met de
[webflasher](#1-eerste-keer-webflasher-usb); zelf bouwen staat onder [Zelf bouwen](#3-zelf-bouwen-alleen-als-je-de-code-wilt-aanpassen).

Op de CYD verschilt dit:
- aanraken, standaard: tik links = knop A, tik rechts = knop B (telt bij het loslaten), dubbele tik = timer stoppen,
  vasthouden (0,8 s, waar dan ook, ook tijdens de timer) = Home Assistant-scherm (zie hieronder). Per gebaar is de
  actie in te stellen onder Klok > Weergave > Aanraken en in Home Assistant (`select.<klok>_aanraken_...`). In een
  menu blijft links A en rechts B, en opent links 3 seconden vasthouden het Home Assistant-scherm.
- touch kalibreren: Klok > Weergave > Aanraken > **Scherm kalibreren** (of de knop in Home Assistant), dan op de klok
  de 4 kruisjes aantikken. Geldt voor het Home Assistant-scherm en de grens tussen links en rechts.
- de BOOT-knop = helderheid: vasthouden en er verschijnt "Licht" met een balk, net als in het instellingenmenu. De
  helderheid loopt van laag naar hoog (daarna weer vanaf laag); laat los bij de stand die je wilt.
- in het startscherm is de BOOT-knop A+B (fabrieksreset)
- lijst om de klok, een eigen tekst erboven en de LED-kleur, in te stellen onder Klok > Weergave; de tekst (standaard
  *Retro Games Clock*) ook in Home Assistant (`text.<klok>_tekst_boven_de_klok`, vanaf v15.95)
- standaardnaam *Pong CYD*, adres `pongcyd.local`
- MQTT-voorvoegsel `pongcyd_` + chip-id (de Wemos: `pongklok_`). Vanaf v15.69; kwam je van een oudere versie, dan
  verschijnt de CYD in Home Assistant als nieuw apparaat en verwijder je het oude zelf.

De verschillen zitten in `platform.h`, `cyd_display.h` en `config.h`.

### Home Assistant bedienen vanaf de CYD (v15.70)

Houd je vinger even (0,8 s) op het scherm: het wisselt van de klok naar een aanraakscherm met je Home Assistant-dashboards
(lampen, schakelaars, thermostaat, gordijnen, scènes, alarm, media, getallen, sensoren en weer). Linksboven op **< Klok** tikken
(of de BOOT-knop) = terug naar de klok. Raak je het scherm een tijd niet aan, dan gaat het vanzelf terug: standaard na
10 seconden, in te stellen bij **Time-out** (0 = nooit vanzelf terug). Tot v15.71 opende de BOOT-knop dit scherm.
Een getal (`number` of `input_number`, bijv. een ingestelde temperatuur) stel je in door op de tegel te tikken: `-`/`+` met
de stap van Home Assistant, en **Min**/**Max**.

![Home Assistant-scherm op de CYD](docs/images/ha-scherm.png)

Instellen op de webpagina van de klok, **Systeem > Home Assistant-scherm**:
1. Adres van Home Assistant, bijvoorbeeld `http://192.168.1.10:8123`.
2. Token: in Home Assistant linksonder op je naam > *Beveiliging* > *Langlevende toegangstokens* > *Token aanmaken*.
3. Klik op **Dashboards ophalen uit Home Assistant**. De klok haalt alles op wat Home Assistant laat zien (vanaf v15.88):
   al je dashboards, ook het Overzicht en dashboards die verborgen zijn in de zijbalk, met elk tabblad als eigen pagina, en
   daarnaast **Alles uit Home Assistant**: al je entiteiten per ruimte (zoals het automatische Overzicht), en wat geen ruimte
   heeft per soort. Daaronder verschijnt een keuzelijst:
   - een vinkje per dashboard (alles van dat dashboard aan of uit) en per pagina;
   - klik op een pagina om de inhoud te zien en per tegel of knoppenrij een vinkje weg te halen;
   - de titel van een pagina kun je daar meteen aanpassen (het knopje in het menu van de klok is klein: kort is beter);
   - onderaan staat hoeveel pagina's, tegels, knoppen en tekens je kiest, met een waarschuwing als het te veel is
     (hooguit 10 pagina's, 24 tegels per pagina, 200 knoppen en 16000 tekens; een pagina met meer dan 24 tegels wordt in delen gesplitst).

   Klik daarna op **Lijst maken (vervangen)** of **Toevoegen aan de lijst**: de tekst in het vak *Pagina's* wordt gemaakt. Die kun je
   daarna nog met de hand aanpassen. Klik dan op **Opslaan en verbinding testen**. Je kunt de lijst ook helemaal zelf typen:
   `# Titel` en daaronder een entiteit per regel. Een eigen naam op een tegel: zet die achter een `|`, bijvoorbeeld
   `light.tas_keuken_keuken_licht | Keuken`. Dashboards met eigen kaarten (custom cards) worden ook doorzocht: elke entiteit die erin
   staat, komt in de lijst. Werkt je token niet als beheerder, dan kan Home Assistant de ruimtes niet geven; dan staat *Alles* per soort.

**Knoppenpagina** (bijvoorbeeld een afstandsbediening): een regel die met `>` begint is een knop met een eigen actie in
Home Assistant, een regel met alleen `-` begint een nieuwe rij (hooguit 6 knoppen per rij en 8 rijen per pagina):

```
# TV
> [op] | remote.send_command | remote.tv | {"command":"DPAD_UP"}
-
> [links] | remote.send_command | remote.tv | {"command":"DPAD_LEFT"}
> [ok] | remote.send_command | remote.tv | {"command":"DPAD_CENTER"} || remote.send_command | remote.tv | {"command":"DPAD_CENTER","hold_secs":0.5}
> [rechts] | remote.send_command | remote.tv | {"command":"DPAD_RIGHT"}
-
> Netflix | remote.turn_on | remote.tv | {"activity":"https://www.netflix.com/title"}
```

Per knop: label, dienst, entiteit (mag leeg) en data als JSON (mag weg).

**Tegels en knoppen samen** (vanaf v15.86): zet je entiteiten en knoppen onder dezelfde `#`-titel, dan staat alles op
één pagina, in de volgorde van de lijst. Tegels staan twee naast elkaar, elke groep knoppen krijgt een eigen rij (met
de hoogte van een tegel), en er passen 4 rijen op een scherm. Is het meer, dan blader je rechtsboven (`1/2 >`).
Bijvoorbeeld:

```
# Luchtreiniger
fan.luchtreiniger | Luchtreiniger
select.luchtreiniger_functie | Functie
> Fan | select.select_option | select.luchtreiniger_functie | {"option":"fan"}
> Circulatie | select.select_option | select.luchtreiniger_functie | {"option":"circulation"}
> Verwarming | select.select_option | select.luchtreiniger_functie | {"option":"heating"}
number.luchtreiniger_temperatuur | Temperatuur
```

geeft: rij 1 de tegels Luchtreiniger en Functie, rij 2 de drie knoppen, rij 3 de tegel Temperatuur.

**Korter:** een regel `= dienst | entiteit | {data}` geldt voor de knoppen eronder (tot de volgende `=` of `#`). Een knop is
dan alleen `> Label | {data}` (en eventueel `|| {data}` voor lang indrukken); de data van de knop komt achter die van de
standaard. Bijvoorbeeld:

```
# Harmony
= remote.send_command | remote.harmony_hub | {"device":76911158,"delay_secs":0.6}
> 1 | {"command":["1"]}
> 2 | {"command":["2"]}
```
 Na `||` volgt wat lang indrukken doet (een klein
driehoekje rechtsonder op de knop). Als label kan ook een symbool: `[op]` `[neer]` `[links]` `[rechts]` `[ok]` `[play]`
`[vorige]` `[volgende]` `[aan]`. `> .` is een lege plek (ruimte tussen knoppen). Minder rijen = grotere knoppen, met
meer ruimte ertussen. Staan er meer knoppenpagina's direct na elkaar in de lijst, dan blader je rechtsboven (`1/2 >`).
**Dashboards ophalen** maakt zo'n pagina zelf van knoppen met een actie (call-service of
perform-action) in je dashboards.
Een keuzelijst (`select.select_option`, `{"option":"..."}`) wil de echte waarde van de optie, zoals die in Home
Assistant bij Ontwikkelhulpmiddelen > Statussen onder `options` staat. De app toont soms een vertaalde naam. Klopt de
optie niet, dan zet de klok de mogelijke waarden op het scherm.

![Knoppenpagina op de CYD (nagebootst)](docs/images/ha-knoppen.png)

#### Welke soorten entiteiten werken? (v15.88)

Elke entiteit komt op een tegel met naam en toestand. **Tik** doet wat in de kolom *Tik* staat. Een tegel met een driehoekje
rechtsonder heeft een eigen scherm. **Vasthouden** (0,8 s) op een tegel zonder eigen scherm opent het *infoscherm*: toestand,
sinds wanneer, de entiteit, en een knop met de actie van een tik (als die er is). Een tik op een tegel zonder actie (een sensor of
een soort die de klok niet kent) opent ook het infoscherm.
Staat er op een pagina maar één tegel met een eigen scherm (geen lamp) en geen knoppen, dan opent dat scherm meteen als je
de pagina kiest; **<** gaat dan terug naar het menu (v15.98).

| Soort | Tegel toont | Tik | Eigen scherm | Hoe ver |
|---|---|---|---|---|
| `light` | Aan/Uit, helderheid in % | aan/uit | vasthouden: aan/uit, -/+, 25/50/100% | gedeeltelijk: geen kleur of kleurtemperatuur |
| `switch`, `input_boolean` | Aan/Uit | aan/uit | - | volledig |
| `fan` | Aan/Uit | aan/uit | - | gedeeltelijk: geen snelheid, draaien of richting |
| `humidifier` | Aan/Uit | aan/uit | - | gedeeltelijk: geen doelvochtigheid of stand |
| `siren` | Aan/Uit | aan/uit | - | volledig (geen toon of volume) |
| `automation` (nieuw) | Aan/Uit | aan/uit zetten | - | volledig (niet los starten) |
| `remote` (nieuw) | Aan/Uit | aan/uit | - | volledig samen met een knoppenpagina (commando's) |
| `group` (nieuw) | Aan/Uit | aan/uit (als de groep aan/uit kan) | - | gedeeltelijk |
| `climate` | nu > ingesteld | eigen scherm | temperatuur -/+ 0,5, aan, uit | gedeeltelijk: geen stand (verwarmen/koelen), preset of ventilator |
| `water_heater` (nieuw) | nu > ingesteld | eigen scherm | als `climate` | gedeeltelijk: geen stand |
| `cover` | stand + % | eigen scherm | open, stop, dicht | gedeeltelijk: stand met schuifbalk en -/+ 10% (v15.89), geen lamellen instellen |
| `valve` (nieuw) | stand + % | eigen scherm | open, stop, dicht | stand met schuifbalk en -/+ 10% (v15.89) als de klep dat kan |
| `number`, `input_number` | getal + eenheid | eigen scherm | -/+ stap, Min, Max | volledig |
| `counter` (nieuw) | getal | eigen scherm | -1, Reset, +1 | volledig |
| `select`, `input_select` | gekozen optie | volgende optie (nieuw) | - | gedeeltelijk: geen keuzelijst; een vaste optie kan met een knop (`select.select_option`) |
| `scene`, `script` | "Tik = start" | starten | - | volledig (script zonder eigen velden) |
| `button`, `input_button` | "Tik = start" | indrukken | - | volledig |
| `media_player` | toestand of titel | eigen scherm | vorige, play/pauze, volgende, volume -/+, aan/uit | gedeeltelijk: geen bron, volumeschuif of hoesje |
| `alarm_control_panel` | toestand | eigen scherm | code intikken, Afwezig, Thuis, Uit | gedeeltelijk: geen Nacht of Vakantie |
| `lock` | Op slot/Open | eigen scherm | op slot, openen | gedeeltelijk: geen "deur openen" (`lock.open`) |
| `vacuum` | toestand | starten of terug naar station | - | gedeeltelijk: geen pauze of zuigkracht |
| `lawn_mower` (nieuw) | toestand | maaien of terug naar station | - | gedeeltelijk: geen pauze |
| `timer` (nieuw) | Loopt/Pauze/Rust | starten of pauze | - | gedeeltelijk: resterende tijd staat er niet |
| `sensor` | waarde + eenheid, datum/tijd | infoscherm | - | alleen tonen |
| `binary_sensor` | Open/Dicht, Beweging/Rustig, ... | infoscherm | - | alleen tonen |
| `weather` | weer + temperatuur | infoscherm | - | alleen tonen |
| `update` (nieuw tekst) | Update!/Actueel | infoscherm | - | alleen tonen (installeren kan niet) |
| `event` | tijd van de laatste keer | infoscherm | - | alleen tonen |
| `person`, `device_tracker`, `sun`, `camera`, `image`, `calendar`, `todo`, `input_text`, `input_datetime`, `text`, `date`, `time`, `datetime`, `schedule`, `air_quality`, overige | toestand | infoscherm | - | alleen tonen (geen toetsenbord, geen beeld) |

Wat (nog) niet kan: kleur van een lamp kiezen, bron of volumeschuif van een mediaspeler, een keuzelijst met alle opties, de
snelheid van een ventilator, de stand van een thermostaat, een positie van een gordijn, tekst typen, en camerabeeld.
Veel daarvan kan wel met een **knop** op een knoppenpagina (`> Label | dienst | entiteit | {data}`), bijvoorbeeld
`> Rood | light.turn_on | light.bank | {"rgb_color":[255,0,0]}` of `> Snel | fan.set_percentage | fan.plafond | {"percentage":100}`.

Camerabeeld en video kan het scherm niet tonen; van een camera of deurbel zie je alleen de toestand. De firmware is
op echte hardware getest (Wemos en CYD sinds v15.90, T-Deck sinds v15.93; v15.93 op alle drie); zie de [CHANGELOG](CHANGELOG.md).

## Eerste keer starten

1. Op het startscherm: **A** = setupmenu, **B** = WiFi wissen, **A+B (3 s)** = fabrieksreset.
2. Zonder opgeslagen WiFi opent de klok het netwerk **PongClock-Setup**. Verbind (telefoon of laptop), open `http://192.168.4.1`, kies je netwerk en sla op.
3. Open `http://pongklok.local`. Op een nieuwe klok is er nog geen portalwachtwoord: de pagina vraagt je er een te kiezen (8-63 tekens), en daarna log je in als `admin`.

> **Bekend probleem:** op sommige exemplaren verschijnen de extra velden in de portal (tijdzone, NTP, 12/24 uur, helderheid, portalwachtwoord) na een fabrieksreset niet, waarschijnlijk omdat de pagina te groot is voor het vrije geheugen. Het WiFi-deel werkt altijd en op de webpagina kun je het wachtwoord en alle andere instellingen kiezen.

## Home Assistant

Vul de MQTT-broker in op de webpagina. De klok meldt zichzelf aan via MQTT-discovery, met een apparaatnaam van de eigen kloknaam (standaard *Pong Klok*, adres `pongklok.local`). De volledige lijst entiteiten en voorbeelden voor automatiseringen staat in [CHANGELOG.md](CHANGELOG.md) (kop *Home Assistant* en de notities bij v13 en v14). Sinds v15.94 staat de firmwareversie ook als sensor *Firmware* (`sensor.<kloknaam>_firmware`) in Home Assistant, zodat je hem op een dashboard kunt zetten.

<img src="docs/images/ha-apparaat.png" width="384" alt="De klok als apparaat in Home Assistant"> <img src="docs/images/ha-apparaten-overzicht.png" width="487" alt="Drie klokken naast elkaar in Home Assistant">

*Links: een deel van de apparaatpagina van de klok in Home Assistant (klok met de naam "Pong Klok woonkamer rood"). Rechts: alle entiteiten van drie klokken naast elkaar.*

## Indeling

```
firmware/pongclock_esp8266/   Arduino-sketch (.ino-bestanden worden samengevoegd: hoofdbestand eerst, dan alfabetisch)
hardware/pcb/                 draagprint: generatorscript, voorbeeld, Gerbers
hardware/cyd/                 User_Setup.h van TFT_eSPI voor de CYD en de T-Deck
hardware/tdeck/               uitleg voor de LilyGO T-Deck (Launcher, bouwen, aannames)
tools/maak_bin.bat, .sh      van de GitHub-zip een .bin maken voor de webupdate
flasher/                      webflasher-pagina (GitHub Pages)
tools/bouw_flasher.sh         bouwt alle borden + webflasher (gebruikt door de workflow)
tools/panel_test/             losse test voor de paneelbedrading
docs/images/                  schermafbeeldingen uit de firmware
CHANGELOG.md                  volledige geschiedenis (Nederlands)
```

## Dank en licentie

- Gebaseerd op de **Pong Clock v5.1 van Nick Hall** (https://123led.wordpress.com/), onder de GPL, met het kleine-lettertype van Richard Shipman zoals vermeld in zijn release notes.
- Bibliotheken: WiFiManager (tzapu), PubSubClient (Nick O'Leary).
- ESP8266-port en uitbreidingen door Gerard, samen gemaakt met Claude (Anthropic).

Het origineel van Nick Hall zegt "Distributed under the terms of the GPL" zonder een versie te noemen. Deze repository wordt verspreid onder de **GNU General Public License v3** (zie [LICENSE](LICENSE)). Deel je een aangepaste versie, houd haar dan onder de GPL en vermeld Nick Hall.
