# Changelog

Volledige wijzigingsgeschiedenis (Nederlands) van de ESP8266-versie en, vanaf v15.58, ook van de CYD-versie (ESP32-2432S028R). De nieuwste staat bovenaan. Bij elke versie staat voor welk board de wijziging geldt: **beide**, **alleen CYD**, **alleen Wemos** of (vanaf v15.93) **alleen T-Deck**.
**Versienummers:** na x.99 volgt altijd (x+1).0, dus na v16.99 komt v17.0 (nooit 16.100). Na v15.100 is eenmalig doorgegaan bij v16.0.
Full change history (in Dutch) of the ESP8266 port and, from v15.58, the CYD (ESP32-2432S028R) version, newest first.

## Nieuw in v16.0 (beide, ook T-Deck)

- **Alleen een nieuw versienummer, geen functionele wijziging.** Na v15.100 gaat de nummering verder bij v16.0, daarna v16.1, v16.2, enzovoort. Een nummer als 15.100 leek op een decimaal getal (kleiner dan 15.99) en was daardoor verwarrend. De firmware is verder precies gelijk aan v15.100.
- De release op GitHub heet `v16.0` en de bestanden heten bijvoorbeeld `pongclock_cyd_v16.0.bin`. De oudere versies hieronder houden hun nummer.
- Niets in de firmware, de webflasher of de release-workflow vergelijkt versienummers als getal: de workflow maakt de release met het nummer uit `config.h` en zet die expliciet op *Latest*.

## Nieuw in v15.100 (beide, ook T-Deck)

- **Helderheid volgt de balk weer, ook in de gedimde slaapperiode.** De klok stuurt elke seconde de helderheid opnieuw naar het scherm (zelfherstel). Daarbij gebruikte hij de helderheid van dat moment: in de slaapperiode met *gedimd* is dat *Helderheid bij gedimd*, niet de waarde van de balk. Gevolg: tijdens het vasthouden van de lichtknop (BOOT op de CYD, trackball op de T-Deck) of bij *Licht* in het instellingenmenu sprong het scherm elke seconde terug naar dim, en na loslaten bleef het dim. Zolang de balk staat, toont het scherm nu altijd precies de waarde van de balk.
- **In de slaapperiode blijft de klok op de helderheid die je instelt.** De balk stelt altijd de gewone helderheid in. Doe je dat tijdens de slaapperiode, dan dimt de klok die nacht niet meer (en toont hij bij *scherm uit* of *klok klein* gewoon de klok) tot de slaapperiode voorbij is; de volgende slaapperiode werkt weer zoals ingesteld. Dit geldt voor de lichtknop (CYD en T-Deck) en voor *Licht* in het instellingenmenu (alle borden).
- **Niet getest op echte hardware.**

## Nieuw in v15.99 (beide, ook T-Deck)

- **Modus Analoog staat op de CYD en T-Deck nu in het Sure-paneel**, precies zoals op de Wemos: links een wijzerplaat van 15 x 15 LED's (ring met uur- en minuutwijzer), rechts de dag boven en de datum onder, of met *Analoog: digitale klok erbij* de tijd uu:mm boven en dag en datum in het kleine lettertype eronder. De lijst om de klok en de tekst boven de klok blijven gewoon staan, net als bij de andere modi.
- De grote wijzerplaat over het hele scherm die v15.97 op de CYD en T-Deck tekende, is helemaal weg. Dat was fout: de klok is een Sure-paneel-thema en alles hoort binnen het nagebootste LED-paneel te blijven.
- Op de Wemos verandert er niets.
- **Niet getest op echte hardware.**

## Nieuw in v15.98 (alleen CYD en T-Deck)

- **Detailscherm meteen open op een pagina met één tegel.** Heeft een pagina van het Home Assistant-scherm maar één entiteit en geen knoppen, en opent een tik op die tegel een eigen scherm, dan zie je dat scherm nu direct als je de pagina kiest, zonder de tussentegel. Voorbeeld: `# Thermostaat` met alleen `climate.woonkamer` opent meteen het scherm met de temperatuur, - 0,5 / + 0,5 en Uit/Aan. Dit geldt voor thermostaten (`climate`, `water_heater`), getallen (`number`, `input_number`), gordijnen en kranen (`cover`, `valve`), mediaspelers, sloten, alarmpanelen en tellers.
- **<** linksboven gaat op zo'n pagina terug naar het menu met pagina's (er is geen tegelpagina meer om naar terug te gaan).
- Niet bij een pagina met één lamp (daar zet een tik de lamp aan/uit) of één sensor (daar is de tegel zelf de informatie); die tonen nog gewoon de tegel. Wil je de tegel toch zien, zet dan een tweede entiteit op de pagina.
- Het scherm wordt na het ophalen van de toestand één keer helemaal opnieuw getekend, zodat naam, knoppen (bijv. stapgrootte en Min/Max bij een getal) en de schuifbalk bij een gordijn kloppen.
- **Niet getest op echte hardware.**

## Nieuw in v15.97 (beide, ook T-Deck)

- **Nieuwe modus Analoog** (modusnummer 17, Setup is nu 18): een ronde wijzerplaat met een uur- en een minuutwijzer, met daarnaast de afkorting van de dag en de datum (dag-maand, bijvoorbeeld *za 19-12*). Het beeld verandert alleen als de minuut verandert. Knop A = modusmenu, knop B = datum, net als bij de andere modi. De modus staat in de keuzelijst Modus, in het modusmenu op de klok, in Home Assistant (`select.<kloknaam>_modus`, optie *Analoog*) en bij *Meedoen met random* (standaard niet aangevinkt).
  - **Wemos (Sure-paneel, 48x16):** links een wijzerplaat van 15 x 15 LED's (een ring met de twee wijzers; een secondewijzer past daar niet in), rechts in 32 kolommen de dag boven en de datum onder.
  - **CYD en T-Deck:** een grote wijzerplaat links op het scherm (ring, minuutstreepjes en dikke uurstreepjes, in de gekozen LED-kleur), rechts de dag en de datum in grote letters. De lijst om de klok en de tekst boven de klok worden in deze modus niet getekend. Zodra er iets anders op het scherm komt (datum, melding, timer, menu, helderheidsbalk), staat het LED-paneel er weer; daarna komt de wijzerplaat terug.
- **Digitale klok erbij, aan of uit.** Op de webpagina onder *Klok > Weergave*: **Analoog: digitale klok erbij**, en in Home Assistant de schakelaar **Analoog met digitale klok** (entiteit `switch.<kloknaam>_analoog_met_digitale_klok`, bijvoorbeeld `switch.pong_klok_analoog_met_digitale_klok`; topics `<mqtt-id>/analoog_digitaal` en `<mqtt-id>/analoog_digitaal/set`). Standaard uit. Staat hij aan, dan staat de tijd ook in cijfers (uu:mm, of in de 12-uursstand zonder voorloopnul) naast de wijzerplaat: op de Wemos boven, met dag en datum eronder in het kleine lettertype; op de CYD/T-Deck boven de dag en de datum. Een wijziging is meteen te zien en wordt bewaard (zit niet in de back-up, net als de lijst om de klok).
- Het random-masker heeft nu 18 bits (Analoog = bit 17); de tekst *Random-modi* in Home Assistant mag daardoor 160 tekens lang zijn (was 120). Bestaande instellingen blijven geldig.
- **Niet getest op echte hardware.**

## Nieuw in v15.96 (alleen CYD en T-Deck)

- **LED-kleur "Rood (Sure-paneel)".** In de keuzelijst LED-kleur (Klok > Weergave) heet rood nu *Rood (Sure-paneel)*, net als *Groen (Sure-paneel)*, en de kleur lijkt meer op de rode LED's van de Sure 2416-panelen. Die stralen rond 625-630 nm; dat rood is dieper dan het rood dat een scherm kan maken, dus de beste benadering is zuiver rood (RGB 255, 0, 0). Het oude rood (255, 16, 0) had een klein beetje groen erin en was daardoor iets oranjer. De gekozen kleur blijft bewaard (zelfde plek in de lijst); stond hij op rood, dan zie je na de update het nieuwe rood.
- De LED-kleur zit niet in Home Assistant (MQTT), dus daar verandert niets. De Wemos heeft echte ledpanelen en geen kleurkeuze.
- **Niet getest op echte hardware.**

## Nieuw in v15.95 (alleen CYD en T-Deck)

- **Tekst boven de klok instelbaar in Home Assistant.** De tekst die je op de webpagina onder *Klok > Weergave* bij *Tekst boven de klok* invult, is nu ook een tekstveld in Home Assistant: **Tekst boven de klok** (entiteit `text.<kloknaam>_tekst_boven_de_klok`, bijvoorbeeld `text.pong_cyd_tekst_boven_de_klok`). Wijzig je hem in Home Assistant, dan staat hij meteen op het scherm en wordt hij bewaard; wijzig je hem op de webpagina, dan ziet Home Assistant de nieuwe waarde. Maximaal 20 tekens, leeg = geen tekst. Je kunt hem ook vanuit een automatisering zetten met `text.set_value`. Topics: `<mqtt-id>/title` (toestand) en `<mqtt-id>/title/set`.
- **Standaardtekst is nu "Retro Games Clock"** (was "Pong"). Dit geldt alleen voor een nieuwe klok of na een fabrieksreset: een klok die al een tekst bewaard heeft, houdt die tekst na de update.
- De Wemos heeft geen tekst boven de klok (het LED-paneel heeft daar geen ruimte voor) en krijgt deze entiteit dus niet; voor de Wemos verandert er niets.
- **Niet getest op echte hardware.**

## Nieuw in v15.94 (beide, ook T-Deck)

- **Firmwareversie als sensor in Home Assistant.** De versie stond alleen in de apparaatinformatie (*Firmware: ESP v15.93*), en die kun je niet op een dashboard zetten. Nu meldt de klok ook een sensor **Firmware** aan (entiteit `sensor.<kloknaam>_firmware`, bijvoorbeeld `sensor.pong_klok_firmware` of `sensor.pong_cyd_firmware`) met dezelfde tekst: `ESP v15.94` (Wemos), `CYD v15.94` of `TDK v15.94` (T-Deck). Hij staat bij de gewone sensoren (niet bij Diagnose), dus ook in het automatische Overzicht, en je kunt hem als kaart of in een entiteitenlijst op elk dashboard zetten. De waarde wordt bij elke (her)verbinding met de broker opnieuw verstuurd, dus na een update zie je meteen de nieuwe versie.
- **Niet getest op echte hardware.**

## Nieuw in v15.93 (alleen T-Deck)

- **Nieuw board: LilyGO T-Deck en T-Deck Plus (ESP32-S3).** Dezelfde sketch bouwt nu ook voor de T-Deck: kies in de Arduino IDE *ESP32S3 Dev Module* (instellingen in [hardware/tdeck/LEESMIJ.md](hardware/tdeck/LEESMIJ.md)). De T-Deck gebruikt de CYD-code (scherm, Home Assistant-scherm, gebaren, kalibratie), met daarbij:
  - Touch via de GT911 (capacitief). Tik links/rechts = A/B, vasthouden = Home Assistant-scherm, net als op de CYD.
  - Toetsenbord: **A** en **B** = knop A en B, **H** = Home Assistant-scherm. Trackball links/rechts = A/B, klikken = BOOT-knop (helderheid, in het startscherm A+B).
  - Standaardnaam *Pong T-Deck*, adres `pongtdeck.local`, MQTT-voorvoegsel `pongtdeck_`.
  - **Launcher** (bmorcelli): installeer `pongclock_tdeck_volledig_vX.bin` vanaf de SD-kaart. Onder Launcher weigert de klok een update via de webpagina; werk hem dan bij via Launcher.
- `hardware/cyd/User_Setup.h` werkt nu voor de CYD **en** de T-Deck (kiest zelf op het board). Voor de CYD verandert er niets. Bouw je zelf voor de T-Deck, kopieer dit bestand dan opnieuw.
- De firmwarecontrole bij *Firmware bijwerken* herkent T-Deck-bestanden (ESP32-S3): een T-Deck-bin wordt op de CYD en de Wemos geweigerd, en omgekeerd.
- Webflasher, release en `tools/maak_bin.bat`/`maak_bin.sh` (keuze 4) kennen de T-Deck: `pongclock_tdeck_vX.bin` (update via WiFi) en `pongclock_tdeck_volledig_vX.bin` (Launcher, of USB vanaf 0x0).
- Voor de CYD en de Wemos verandert er niets aan de werking.
- **Getest op echte hardware**, op de T-Deck, de CYD en de Wemos: v15.93 werkt op alle drie de borden (op de T-Deck met de standaardinstelling voor de touch). Daarmee draait ook alles uit v15.91 en v15.92 op echte hardware; bij die versies staat nog "niet getest" zoals het toen was. Of de T-Deck een gewone of een Plus was, is niet bevestigd; de touchrichting van de gewone T-Deck tegenover de Plus blijft een aanname (`TDECK_PLUS` in `config.h`, standaard Plus; kalibreren lost het ook op). `maak_bin.bat` (Windows) is voor de T-Deck niet getest.

## Nieuw in v15.92 (alleen CYD)

- **Gordijn/klep-scherm: knoppen in de volgorde Dicht, Stop, Open.** Op het detailscherm van een cover of valve (tik op de tegel) stond de rij met drie knoppen als Open, Stop, Dicht. Nu staat **Dicht** links, **Stop** in het midden en **Open** rechts, net als de schuifbalk erboven (links dicht, rechts open). De aanraakvlakken schuiven mee. De volgorde zit vast in de firmware en is niet instelbaar.
- **Niet getest op echte hardware.**

## Nieuw in v15.91 (beide)

- **De webpagina laat zien of de RTC echt de tijd bijhoudt.** Onder **Tijd > Synchronisatie** stond bij RTC alleen "aanwezig" (de klokchip DS3231 antwoordt). Nu staat daar de tijd die de RTC zelf telt, met het **verschil in seconden** met de tijd van de klok, bijvoorbeeld `13-12-2026 17:45:02 (verschil +0 s)`. De regel loopt mee met de pagina (elke minuut ververst).
  - 0 of ±1 s is normaal: de RTC telt in hele seconden. Bij elke NTP-tijd wordt de RTC opnieuw gezet, dus een groot verschil betekent dat de RTC niet goed loopt.
  - Kan de RTC geen geldige tijd geven (batterij leeg of nog nooit gezet), dan staat er "aanwezig, maar geen geldige tijd".
  - Bewaart de batterij de tijd ook zonder stroom? Haal de stroom eraf, wacht een paar minuten en start de klok zonder WiFi (bijvoorbeeld met de router uit): klopt de tijd dan, dan komt die uit de RTC.
- **Niet getest op echte hardware.**

## Nieuw in v15.90 (beide)

- **Random wisselt weer betrouwbaar van modus, ook 's nachts in de slaapstand "Gedimd".** Hoe het interval werkte: na elke wissel rekende de klok de **minuut van de dag** van de volgende wissel uit (nu + interval, bijvoorbeeld 01:47 bij 2 minuten) en wisselde alleen als hij precies in die minuut keek. Stond de lus die hele minuut even stil (netwerk, Home Assistant/MQTT opnieuw verbinden, weer ophalen, een melding) of versprong de tijd (correctie uit NTP of de RTC), dan werd de wissel gemist en bleef de klok **tot dezelfde minuut de volgende dag** in dezelfde modus staan. Nu is de wissel een echt tijdstip: is het bereikt of al voorbij, dan wisselt de klok meteen; springt de tijd terug, dan wordt opnieuw gepland.
- De seriële monitor meldt bij elke random-wissel de modus en over hoeveel minuten de volgende komt.
- Random kiest nu altijd een **andere** modus dan de huidige (als er meer dan één modus meedoet). Voorheen kon hij dezelfde modus opnieuw kiezen, en dan leek het alsof er niets gebeurde.
- Slaapstand "Scherm uit" en "Klok klein": daar staat de klok in een eigen slaapscherm en worden geen modi getoond, dus wisselt er ook niets. Na de slaapperiode (of als je hem met een knop/aanraking wakker maakt) kiest random meteen een nieuwe modus. Dat was al zo en is niet veranderd.
- **Getest op echte hardware**, op zowel de Wemos als de CYD: deze versie werkt op beide borden. Daarmee draait ook alles uit de eerdere versies hieronder op echte hardware; bij die versies staat nog "niet getest" zoals het toen was.

## Nieuw in v15.89 (alleen CYD)

- **Schuifbalk voor gordijnen en rolluiken** (`cover`, en kleppen `valve` met `valve.set_valve_position`) op het Home Assistant-scherm. Tik op de tegel van bijvoorbeeld "Vitrage achter": boven de knoppen **Open** / **Stop** / **Dicht** staat nu een schuifbalk van **Dicht** (links, 0%) naar **Open** (rechts, 100%), met daaronder de knoppen **- 10%** en **+ 10%**.
  - Sleep over de balk: het percentage loopt groot mee in beeld. Pas bij loslaten gaat de opdracht naar Home Assistant (`cover.set_cover_position` met `position` 0-100), zodat de klok HA niet overspoelt.
  - `- 10%` / `+ 10%` stellen de stand in stappen van 10% bij (binnen 0-100).
  - Alleen bij covers en kleppen die een stand kunnen krijgen (`supported_features` met "set position", of anders als `current_position` er is). Andere covers houden het oude scherm met alleen Open / Stop / Dicht.
- **Niet getest op echte hardware.**

## Nieuw in v15.88 (alleen CYD)

- **Dashboards ophalen haalt nu echt alles op, en jij kiest wat er op de klok komt.**
  - Ook het standaard-dashboard (Overzicht) en dashboards die verborgen zijn in de zijbalk. Voorheen werden die overgeslagen.
  - Elk tabblad (view) van een dashboard wordt een eigen pagina; voorheen kwam alles van een dashboard op één pagina en viel alles na de 24e entiteit weg.
  - Daarnaast **Alles uit Home Assistant**: al je entiteiten per ruimte (zoals het automatische Overzicht; verborgen, uitgeschakelde en diagnose-entiteiten niet), en wat geen ruimte heeft per soort. Ook automatische dashboards en tabbladen van één ruimte worden zo gevuld.
  - Meer soorten worden herkend (onder andere `number`, `select`, `input_select`, `counter`, `timer`, `automation`, `valve`, `water_heater`, `lawn_mower`, `update`, `event`).
  - Na het ophalen verschijnt een keuzelijst: een vinkje per dashboard, per pagina en (klik op de pagina) per tegel en per knoppenrij; de titel van een pagina pas je daar aan. Onderaan staat hoeveel pagina's, tegels, knoppen en tekens je kiest, met een waarschuwing boven 10 pagina's, 200 knoppen of 16000 tekens. Een pagina met meer dan 24 tegels wordt in delen gesplitst.
  - **Lijst maken (vervangen)** of **Toevoegen aan de lijst** vult het vak *Pagina's* in de bekende tekstvorm; met de hand aanpassen kan daarna nog.
  - Zonder beheerdersrechten van het token kan Home Assistant geen ruimtes geven; dan staat *Alles* per soort.
- **Elke soort entiteit doet iets op het HA-scherm.**
  - Infoscherm: een tik op een tegel zonder actie (sensor, onbekende soort) of vasthouden op een tegel zonder eigen scherm toont de toestand groot, sinds wanneer, de entiteit en een knop met de actie van een tik.
  - Nieuw te bedienen: `select`/`input_select` (tik = volgende optie), `automation` en `remote` (aan/uit), `group` (aan/uit), `valve` (scherm open/stop/dicht), `water_heater` (scherm als thermostaat), `lawn_mower` (maaien/terug), `timer` (start/pauze), `counter` (scherm -1/Reset/+1).
  - Nieuwe teksten: `update` (Update!/Actueel), zon op/onder, Maait, Fout; een tijdstip als toestand (bijv. `event`) als datum en tijd.
- README: tabel met alle soorten entiteiten en wat je ermee kunt.
- **Niet getest op echte hardware.**

## Nieuw in v15.87 (alleen CYD)

- **Getallen instellen op het Home Assistant-scherm** (`number` en `input_number`, bijvoorbeeld de temperatuur van een luchtreiniger of kachel). Tik op de tegel: net als bij een thermostaat opent een scherm met de waarde groot in beeld, daaronder de grenzen, en de knoppen `- stap` / `+ stap` en **Min** / **Max**.
  - Stap, minimum en maximum komen uit Home Assistant (`step`, `min`, `max`); zonder stap is het 1. De waarde blijft binnen de grenzen en op de stappen van Home Assistant.
  - Bediend met `number.set_value` (of `input_number.set_value`). De nieuwe waarde staat meteen op het scherm; daarna haalt de klok hem weer op.
  - Op de tegel staat rechtsonder het driehoekje dat er een eigen scherm achter zit.
- **Niet getest op echte hardware.**

## Nieuw in v15.86 (alleen CYD)

- **Tegels en knoppen samen op één pagina.** Stond er onder een `#`-titel ook maar één knop (`> ...`), dan werd de hele pagina een knoppenpagina en verdwenen de tegels (entiteiten) van die pagina. Nu wordt het een gemengde pagina:
  - alles in de volgorde van de lijst;
  - tegels twee naast elkaar; komt er een knop tussen, dan begint daarna een nieuwe rij;
  - elke groep knoppen staat op een eigen rij met de hoogte van een tegel (hooguit 6 per rij, `-` begint een nieuwe rij);
  - 4 rijen per scherm; zijn het er meer, dan blader je rechtsboven (`1/2 >`).
- Tegels werken zoals op een gewone pagina (tikken, lang indrukken, toestand bijwerken), knoppen zoals op een knoppenpagina (ook lang indrukken met `||`).
- Pagina's met alleen knoppen of alleen tegels werken als voorheen. Bladeren tussen knoppenpagina's die na elkaar staan geldt alleen voor pagina's met alleen knoppen.
- **Niet getest op echte hardware.**

## Nieuw in v15.85 (alleen CYD)

- **Keuzelijst-knoppen (`select.select_option`) en "ongeldige opdracht (400)".** De klok stuurt de opdracht goed door (`{"entity_id":"select...","option":"Circulatie"}`), maar Home Assistant weigert hem met 400 als de optie niet precies zo in de lijst `options` van de entiteit staat. De app van Home Assistant toont vaak een vertaalde naam (bijv. "Circulatie"), terwijl de dienst de echte waarde wil (vaak Engels of in kleine letters).
  - Krijgt een knop met `select_option` (ook `input_select`) een 400, dan haalt de klok de opties van de entiteit op. Verschilt alleen hoofdletters of spaties, dan probeert hij het meteen nog een keer met de juiste schrijfwijze.
  - Bestaat de optie echt niet, dan staat er op het scherm "Optie bestaat niet" met alle mogelijke waarden, zodat je ziet wat je in de lijst moet zetten. Tik of wacht 8 seconden om terug te gaan.
  - De seriële log toont bij een 400 ook de uitleg van Home Assistant.
- Werkt met de lange vorm (`> Label | select.select_option | select.x | {"option":"..."}`) en de korte vorm (`= select.select_option | select.x` en `> Label | {"option":"..."}`).
- **Niet getest op echte hardware.**

## Nieuw in v15.84 (alleen CYD)

- **Touch kalibreren.** Op de webpagina onder Klok > Weergave > Aanraken staat de knop **Scherm kalibreren** (en in Home Assistant de knop "Aanraken kalibreren"). Op de klok verschijnen dan na elkaar 4 kruisjes in de hoeken: tik er precies op. Daarna staat er "OK" en is de kalibratie opgeslagen (in het geheugen van de klok, LittleFS).
- De kalibratie geldt voor de knoppen van het Home Assistant-scherm en voor de grens tussen links (knop A) en rechts (knop B): dat is dan precies het midden van het scherm. Ook een omgedraaid scherm (links/rechts of boven/onder) wordt zo vanzelf goed.
- Klopt de meting niet (bijvoorbeeld naast een kruisje getikt), dan staat er "Mislukt" en blijft de oude instelling. 30 seconden niets aanraken = stoppen zonder iets te veranderen.
- Met **Standaard** gaat de kalibratie terug naar de vaste waarden uit `config.h`. Op de webpagina zie je of het scherm gekalibreerd is.
- Werkt ook als de touch helemaal niet goed reageert: je start het via de webpagina. Bewust niet met de BOOT-knop bij het opstarten, want die is daar de fabrieksreset. Een fabrieksreset wist de kalibratie niet.
- Webpagina, timer: de tekst onder de timer zegt op de CYD nu "dubbele tik = stoppen" in plaats van "1,5 s vasthouden".
- **Niet getest op echte hardware.**

## Nieuw in v15.83 (alleen CYD)

- **Aanraakfuncties instelbaar**, op de webpagina (Klok > Weergave, onder "Aanraken") en in Home Assistant. Er zijn vier gebaren: **tik links**, **tik rechts**, **dubbele tik** en **vasthouden** (0,8 s). Per gebaar kies je een actie: Niets, Knop A, Knop B, Home Assistant-scherm of Timer stoppen. Zo kun je bijvoorbeeld knop A en B omwisselen.
- Standaard: tik links = knop A, tik rechts = knop B, **dubbele tik = timer stoppen**, vasthouden = Home Assistant-scherm. Stopt een dubbele tik de timer, dan staat er even "STOP", net als vroeger bij vasthouden. Loopt er geen timer, dan doet "Timer stoppen" niets.
- De instellingen gelden overal buiten de menu's, dus ook tijdens de timer. In het instellingenmenu en het modusmenu blijft links knop A en rechts knop B (anders kun je daar niets meer instellen); links 3 seconden vasthouden opent daar het Home Assistant-scherm. Bij "TIJD" (tijd is om) zet elke aanraking het alarm uit.
- Heeft de dubbele tik een actie, dan telt een enkele tik pas als er binnen 0,35 seconde geen tweede komt. Zet je de dubbele tik op "Niets", dan reageert een tik weer meteen bij het loslaten.
- Home Assistant (MQTT): vier nieuwe keuzelijsten onder Configuratie, bijvoorbeeld `select.pong_cyd_aanraken_tik_links`, `..._aanraken_tik_rechts`, `..._aanraken_dubbele_tik` en `..._aanraken_vasthouden`.
- Bestaande instellingen blijven bewaard; zonder keuze gelden de standaarden. Niet in de back-up van de instellingen.
- **Niet getest op echte hardware.**

## Nieuw in v15.82 (alleen CYD)

- **Fix: tijdens de timer opende lang aanraken het Home Assistant-scherm niet, maar stopte het de timer.** In de timer telde het scherm 1,5 seconde vasthouden als "stoppen" (dat komt van de knoppen van de Wemos), dus de lange aanraking voor Home Assistant kwam nooit aan. Nu werkt de touch tijdens het aftellen net als in de andere modi: lang aanraken (0,8 s) opent het Home Assistant-scherm en de timer loopt gewoon door. Na het sluiten staat de timer er weer.
- Vasthouden = stoppen is er op de CYD dus niet meer. Een lopende timer stop je via de webpagina of Home Assistant (MQTT), en vanaf v15.83 met een dubbele tik. Op de Wemos blijft vasthouden = stoppen.
- Een korte tik tijdens het aftellen doet nog steeds niets. Bij "TIJD" (tijd is om) zet elke aanraking het alarm meteen uit, zoals voorheen.
- De BOOT-knop (helderheid) doet tijdens de timer nog steeds niets.
- **Niet getest op echte hardware.**

## Nieuw in v15.81 (beide)

- **Fix: in de lava-modus begon het lava-patroon soms opnieuw.** Elke keer dat de lava-modus opnieuw startte, koos hij een nieuwe willekeurige beginstand en wiste hij eerst het scherm. Dat gebeurde bijvoorbeeld als de random-modus (elke minuut wisselen) weer lava koos, of na de datum, een melding of een wijziging via de webpagina. Nu loopt het patroon altijd door waar het was; alleen de tijd wordt bijgewerkt. Alleen na het aanzetten van de klok is de beginstand willekeurig.
- Bij het opnieuw starten wordt het scherm niet meer eerst leeggemaakt, dus ook geen korte zwarte flits.

## Nieuw in v15.80 (alleen CYD)

- **Duidelijkere verbindingstest** bij "Opslaan en verbinding testen". De oude test vroeg alleen `/api/` op en vertaalde een 404 als "entiteit niet gevonden", terwijl er helemaal geen entiteit getest werd: de 404 kwam van het adres zelf.
  - Eerst verbinding en token: `/api/config` (en anders `/api/`). 401 = token klopt niet, 404 = op dit adres antwoordt geen Home Assistant (adres, poort of reverse proxy), een negatief getal = niet bereikbaar.
  - Als dat goed is, controleert de klok tot 12 entiteiten uit de lijst (tegels en knoppen, hooguit 8 seconden) en noemt de eerste 4 die Home Assistant niet kent, bijvoorbeeld "Verbinding en token in orde. 9 entiteiten gecontroleerd; niet gevonden in Home Assistant: switch.oude_lamp."
  - Tijdelijke haperingen tellen niet meer als fout: mislukt de verbinding (anders dan een fout token), dan wacht de klok 1,5 seconde en probeert het nog een keer. Een entiteit die 404 geeft, wordt nog een keer gevraagd voordat hij als "niet gevonden" wordt gemeld. Lukt het dan nog niet, dan zegt de melding dat het ook tijdelijk kan zijn.
  - De melding is groen als alles klopt en rood als er iets mis is.
- Het Home Assistant-scherm op de klok gebruikt dezelfde verbindingstest (alleen verbinding en token).
- **Niet getest op echte hardware.**

## Nieuw in v15.79 (alleen CYD)

- **Fix: met een lege lijst met pagina's deed "Opslaan en verbinding testen" niets** (sinds v15.76). Een lege lijst gaat nu gewoon met het formulier mee: adres, token en time-out worden opgeslagen, de lijst wordt leeggemaakt en de verbinding wordt getest. Komt er bij `/hapages` toch geen tekst aan, dan geldt dat als een lege lijst in plaats van een fout.
- **Niet getest op echte hardware.**

## Nieuw in v15.78 (alleen CYD)

- **Fix: "Opslaan en verbinding testen" leek niets te doen.** Was de lijst met pagina's langer dan 12000 tekens (bijvoorbeeld na Dashboards ophalen, of doordat de browser bij verversen de vorige inhoud van het tekstvak terugzette), dan weigerde de pagina op te slaan, maar de melding stond bovenaan bij "Dashboards ophalen" en niet bij de knop. Nu:
  - staat elke melding (opslaan, te lang, fout van de klok) direct boven de knop, in rood bij een fout, en scrolt de pagina ernaartoe;
  - telt een teller onder het tekstvak live mee (in bytes, zoals de klok het opslaat);
  - zegt de melding na opslaan hoeveel pagina's en knoppen er zijn opgeslagen;
  - zet de browser de oude inhoud van het tekstvak niet meer terug (autocomplete uit), en blokkeert de browser het opslaan niet meer stilletjes met een maximumlengte op het tekstvak.
- **Korte schrijfwijze voor knoppen:** `= dienst | entiteit | {data}` geldt voor de knoppen eronder; een knop is dan alleen `> Label | {data}` (en `|| {data}` voor lang indrukken). De data van de knop komt achter die van de standaard. Bestaande lijsten werken zoals ze zijn.
- **Dashboards ophalen** schrijft knoppen nu in die korte vorm (een `=`-regel zodra twee of meer knoppen dezelfde dienst, entiteit en vaste data hebben). Een afstandsbediening met veel Harmony-knoppen wordt zo 2 tot 4 keer korter.
- De lijst mag nu 16000 bytes zijn (was 12000) en er passen 200 knoppen in totaal (was 96). Opslaan maakt een kopie minder van de lijst, zodat dat geheugen er ook echt is. Verder verhogen doe ik liever niet: de klok houdt de lijst ook in het geheugen en moet daarnaast nog met Home Assistant (https) kunnen praten.
- **Niet getest op echte hardware.** Gecompileerd voor CYD en Wemos; script en lijst-lezer op de pc getest.

## Nieuw in v15.77 (alleen CYD)

- **Lang aanraken opent het Home Assistant-scherm nu altijd**, ook als de klok de datum laat zien, een animatie of spelletje draait, een melding toont of even wacht. Voorheen keek de klok alleen naar het scherm als een modus naar de knoppen vroeg; tijdens bijvoorbeeld de datum gebeurde dat niet. Nu kijkt elke `delay()` in de firmware tussendoor (elke 10 ms) of het scherm lang wordt aangeraakt. Hetzelfde geldt voor de BOOT-knop (helderheid).
- **In het modusmenu, het instellingenmenu en tijdens de timer** werkt de touch nog direct (B vasthouden telt door, vasthouden stopt de timer). Daar open je het Home Assistant-scherm door de **linkerhelft 3 seconden** vast te houden. Let op: in het menu telt die aanraking eerst gewoon als knop A.
- Een korte tik die de klok niet meteen las (bijvoorbeeld tijdens een animatie), blijft nu tot 2 seconden bewaard in plaats van te verdwijnen.
- Niet tijdens het opstartscherm (dan is Home Assistant nog niet klaar), en niet midden in een verzoek van de webpagina of MQTT; dan opent het scherm meteen daarna.
- **Niet getest op echte hardware.** Gecompileerd voor CYD en Wemos.

## Webflasher en automatische builds (beide, geen nieuwe firmwareversie)

- **Flashen zonder Arduino IDE:** de webflasher op https://mrbreaker666.github.io/ESP8266_ESP32CYD_PongClock/ zet de firmware via USB vanuit Chrome of Edge op het bord. Hij herkent het bord zelf (ESP32 = CYD, ESP8266 = Wemos). Gebouwd met ESP Web Tools 10.5.2, dat mee op de site staat.
- **Altijd de laatste .bin:** bij elke wijziging op `main` bouwt een GitHub Actions-workflow de firmware voor beide borden en zet de bestanden op de webflasher en bij een release met het versienummer: `pongclock_cyd_vX.bin` (update via WiFi), `pongclock_cyd_volledig_vX.bin` (CYD, alles voor USB vanaf 0x0: bootloader, partitietabel, boot_app0 en app) en `pongclock_wemos_vX.bin` (WiFi en USB).
- Bij een pull request bouwt de workflow alleen, als controle.
- De bestanden hebben het versienummer in de naam, net als bij `maak_bin`: `pongclock_cyd_v15.76.bin`, `pongclock_cyd_volledig_v15.76.bin` en `pongclock_wemos_v15.76.bin`. Bij een nieuwe build van dezelfde versie worden oude bestanden uit die release weggehaald.
- README (nl en en): nieuw hoofdstuk **Flashen en bijwerken** (webflasher, bijwerken via WiFi, welke .bin waarvoor); zelf bouwen met de Arduino IDE en `maak_bin` staan er nu als alternatief.
- Nieuw: `flasher/index.html`, `tools/bouw_flasher.sh`, `.github/workflows/firmware.yml`.
- Getest: bouwen van beide borden en het samenvoegen van de CYD-image; de pagina laadt in Chromium en vindt de bestanden. **Niet getest: echt flashen op een bord.**

## Nieuw in v15.76 (alleen CYD)

- **Fix: na "Opslaan en verbinding testen" was de lijst met pagina's leeg** (en zei de CYD "Nog niet ingesteld"), terwijl de verbindingstest wel lukte. Waarschijnlijke oorzaak (niet op hardware nagemeten): de lijst ging mee in het formulier en werd daarvoor url-gecodeerd. Met de JSON van knoppen wordt de tekst dan zo'n 3 keer zo groot, en de webserver van de ESP32 maakt er bij het uitpakken nog een paar kopieën van. Daar was niet genoeg aaneengesloten geheugen voor, en dan kwam de lijst leeg aan en werd een lege lijst opgeslagen.
- Nu stuurt de browser de lijst eerst los als platte tekst (`/hapages`) en daarna de rest van het formulier. Lukt het opslaan van de lijst niet, dan zie je een melding en blijft de oude lijst staan. Zonder JavaScript werkt het formulier nog zoals vroeger.
- Is de lijst langer dan 12000 tekens, dan meldt de pagina dat voor het opslaan.
- De seriële log toont bij opslaan hoeveel tekens en pagina's er zijn opgeslagen en hoeveel geheugen er vrij is.

## Nieuw in v15.75 (alleen CYD)

- Knoppenpagina: **grotere knoppen met meer ruimte ertussen** als er weinig rijen zijn (vanaf ongeveer 40 pixels per rij 10 pixels tussenruimte), zodat je minder snel naast een knop tikt. Tikken in de ruimte tussen knoppen doet niets. Tekst op een knop wordt zo groot als past, symbolen ook iets groter.
- `> .` is een lege plek, om knoppen netjes te schikken (bijvoorbeeld de pijl omlaag midden onder de OK-knop).
- **Bladeren tussen knoppenpagina's:** staan er meer knoppenpagina's direct na elkaar in de lijst, dan staat rechtsboven `1/2 >`; tikken gaat naar de volgende. Zo verdeel je een afstandsbediening over twee pagina's (met twee `#`-regels).
- Dashboards ophalen weet niet hoe jij de knoppen wilt verdelen: het zet alle knoppen van een dashboard op een pagina (tot 8 rijen). Verdeel ze daarna zelf met een extra `# Titel`-regel.
- **Niet getest op echte hardware.**

## Nieuw in v15.74 (alleen CYD)

- **Knoppenpagina op het Home Assistant-scherm**, bijvoorbeeld voor een afstandsbediening: een pagina met rijen knoppen, waarbij elke knop een eigen actie (dienst) in Home Assistant aanroept, en desgewenst een andere actie bij lang indrukken.
- Instellen in dezelfde lijst met pagina's (webpagina, Systeem > Home Assistant-scherm), een regel per knop: `> Label | domein.dienst | entiteit | {data}`, eventueel gevolgd door `|| domein.dienst | entiteit | {data}` voor lang indrukken. Een regel met alleen `-` begint een nieuwe rij. Hooguit 6 knoppen per rij, 8 rijen per pagina en 96 knoppen in totaal.
- Symbolen als label: `[op]` `[neer]` `[links]` `[rechts]` `[ok]` `[play]` `[vorige]` `[volgende]` `[aan]`. Andere labels zijn tekst; past die niet, dan wordt ze kleiner. Iconen uit Home Assistant (mdi) kan de klok niet tonen.
- **Dashboards ophalen** neemt knoppen met een actie (`call-service` of `perform-action`) uit rasters en horizontale stapels zelf over als knoppenpagina, met een passend label (bijv. DPAD_UP wordt `[op]`, VolumeUp `Vol+`, mdi:netflix `Netflix`).
- Een fout van Home Assistant bij een knop staat in rood in de titelbalk.
- Op een knoppenpagina staan alleen de knoppen; entiteiten op dezelfde pagina worden niet getoond. De lijst mag nu 12000 tekens lang zijn (was 6000).
- **Niet getest op echte hardware of een echte Home Assistant.** Gecompileerd voor CYD en Wemos; het ophalen is getest met een nagebootste Home Assistant en het schermontwerp op de pc nagebootst.

## Nieuw in v15.73 (alleen CYD)

- **Time-out voor het Home Assistant-scherm:** raak je het scherm niet aan, dan gaat het na een instelbare tijd vanzelf terug naar de klok. Standaard 10 seconden (was vast 2 minuten). In te stellen op de webpagina onder **Systeem > Home Assistant-scherm > Time-out** (in seconden, tot 3600). **0 = uit**: het scherm blijft open tot je op "< Klok" tikt of de BOOT-knop indrukt.
- Als de timer afloopt gaat het scherm nog steeds altijd terug naar de klok.
- De time-out staat bij adres en token in het flashbestandssysteem; net als die (nog) niet in de back-up. Een fabrieksreset zet hem terug op 10 seconden.
- **Niet getest op echte hardware.** Gecompileerd voor CYD en Wemos.

## Nieuw in v15.72 (alleen CYD)

- **Home Assistant-scherm openen met lang aanraken:** houd je vinger 0,8 seconde op het scherm (waar dan ook) en het Home Assistant-scherm gaat open. Terug naar de klok: linksboven op "< Klok" tikken (de BOOT-knop werkt daar ook nog).
- Zodat een lange aanraking niet ook knop A of B is, telt een korte tik nu pas bij het **loslaten**. In het modusmenu, het instellingenmenu en tijdens de timer werkt de touch zoals vroeger (meteen, en vasthouden telt door), en opent lang aanraken daar niets.
- **BOOT-knop = helderheid:** houd de BOOT-knop ingedrukt en er verschijnt "Licht" met een balk, net als bij Licht in het instellingenmenu. De helderheid loopt dan vanzelf van laag naar hoog (0 tot 15 in 4 seconden, daarna weer vanaf 0) en de balk loopt mee. Laat los bij de helderheid die je wilt: die blijft staan en wordt opgeslagen (ook zichtbaar in de webpagina en Home Assistant). Een seconde later staat de klok er weer.
- In het startscherm blijft de BOOT-knop A+B (fabrieksreset).
- Tijdens de timer stop je met de touch (vasthouden), niet meer met de BOOT-knop; in de menu's doet de BOOT-knop niets.
- Tijden aan te passen in `config.h`: `TOUCH_LONG_MS`, `TOUCH_TAP_MS`, `HELDER_STEP_MS`, `HELDER_SHOW_MS`.
- **Niet getest op echte hardware.** Gecompileerd voor CYD en Wemos.

## Nieuw in v15.71 (alleen CYD)

- Home Assistant-scherm: een tegel kan een eigen naam krijgen. Zet in de lijst met pagina's (webpagina, Systeem > Home Assistant-scherm) de naam achter een `|`, bijvoorbeeld `light.tas_keuken_keuken_licht | Keuken`. Zonder `|` blijft het de naam uit Home Assistant, dus bestaande lijsten werken zoals voorheen.
- "Dashboards ophalen" neemt een eigen naam die je in een dashboardkaart van Home Assistant hebt gezet (`name:`) meteen zo over.
- Een te lange naam of titel wordt afgekapt met een punt aan het eind (op een tegel passen 12 tekens).

## Nieuw in v15.70 (alleen CYD)

- **Home Assistant-scherm:** druk kort op de **BOOT**-knop achterop de CYD en het scherm wisselt van de klok naar een aanraakscherm waarmee je Home Assistant bedient. Nog een keer drukken (of linksboven op "< Klok" tikken) en je bent terug bij de klok. Na 2 minuten zonder aanraken gaat de klok vanzelf terug, en ook als de timer afloopt. De BOOT-knop blijft in het startscherm A+B (fabrieksreset).
- Het scherm toont je eigen dashboards als knoppen (bijvoorbeeld Verlichting, Thermostaat, Gordijnen, Alarm). Per dashboard staan de entiteiten als tegels met naam en toestand, 8 per scherm (meer: rechtsboven bladeren).
  - Tik op een lamp, schakelaar, ventilator of input_boolean: aan/uit. Lamp even vasthouden: helderheid (-, +, 25%, 50%, 100%).
  - Scène, script en knop: tik = starten.
  - Eigen scherm voor thermostaat (temperatuur -/+ 0,5, aan/uit), gordijnen/zonnescherm (open, stop, dicht), media (vorige, play/pauze, volgende, volume, aan/uit), alarm (cijfercode, afwezig, thuis, uit) en slot.
  - Alleen tonen: sensoren (met eenheid), deur/raam/beweging, weer (in het Nederlands, met temperatuur), personen en camera's (alleen de toestand: camerabeeld kan dit scherm niet laten zien).
- Instellen op de webpagina onder **Systeem > Home Assistant-scherm**: adres van Home Assistant, een langlevend toegangstoken en de pagina's. De knop **Dashboards ophalen uit Home Assistant** leest je dashboards (via de browser) en zet per dashboard de entiteiten in de lijst; daarna kun je die nog aanpassen. Bij opslaan test de klok meteen de verbinding.
- De klok praat alleen met Home Assistant zolang het scherm open is (REST API, korte time-outs; lukt verbinden niet, dan wacht hij 10 seconden). De klok, de webpagina en MQTT lopen intussen gewoon door.
- Opslag in het flashbestandssysteem (LittleFS, partitie Minimal SPIFFS); de eerste start na de update formatteert dat eenmalig. Een fabrieksreset wist ook adres, token en pagina's. Die drie staan (nog) niet in de back-up.
- Geen nieuwe bibliotheken nodig. De firmware wordt ongeveer 200 kB groter (67% van de ruimte).
- **Niet getest met echte hardware of een echte Home Assistant.** Gecompileerd voor CYD en Wemos; het schermontwerp is op de pc nagebootst. Tikken op de verkeerde plek? Pas `HD_TOUCH_X_MIN/MAX` en `HD_TOUCH_Y_MIN/MAX` in `config.h` aan (de seriele log toont bij elke tik de ruwe waarden).

## Nieuw in v15.69 (alleen CYD)

- Het MQTT-voorvoegsel van de CYD is nu `pongcyd_` + chip-id (was `pongklok_` + chip-id, net als de Wemos). Alle topics en de Home Assistant-ontdekking gebruiken dit voorvoegsel. De Wemos houdt `pongklok_`.
- **Let op bij de update:** in Home Assistant verschijnt de CYD daardoor als een nieuw apparaat, en het oude apparaat blijft als "niet beschikbaar" staan. Verwijder het oude apparaat zelf (Instellingen > Apparaten en diensten > MQTT > het oude apparaat > Verwijderen). Automatiseringen die topics met `pongklok_` van de CYD gebruiken, moet je aanpassen naar het nieuwe voorvoegsel; dat staat op de webpagina onder Systeem.

## Nieuw: maak_bin.sh voor Linux (na v15.68)

- `tools/maak_bin.sh` maakt op Linux (bijvoorbeeld Linux Mint) van de GitHub-zip een .bin voor de webupdate, net als `maak_bin.bat` op Windows: CYD, Wemos of allebei, met dezelfde borden, bibliotheken en bestandsnamen. Gebruikt de arduino-cli uit de Arduino IDE 2 (ook uit de AppImage). Uitleg, ook over de dialout-groep en flashen met esptool, in `tools/README.md`. De firmware zelf is niet veranderd.
- `maak_bin.sh` installeert na een vraag zelf wat ontbreekt: het esp32-bord (vast op 2.0.17) en/of esp8266-bord, de bibliotheken en `User_Setup.h` voor de CYD.
- `maak_bin.sh` controleert ook of Python de module pyserial heeft (nodig voor esptool van de esp32-core) en biedt aan `python3-serial` te installeren.

## Nieuw in v15.68 (beide, deels alleen CYD)

- Pong-modus (beide): fout opgelost waarbij de tijd een minuut bleef achterlopen (bijvoorbeeld van 15:01 meteen naar 15:03). Het batje mist de bal alleen in seconde 59; was de klok precies dan even bezig, dan werd de nieuwe minuut pas een minuut later getoond. Loopt de getoonde tijd achter, dan mist een batje nu alsnog meteen.
- Alleen CYD: de time-outs voor MQTT en het weer ophalen stonden in milliseconden, maar de ESP32 rekent die in seconden (1500 werd 25 minuten). Was de MQTT-broker of wttr.in even niet bereikbaar, dan kon het scherm daardoor lang stilstaan. Nu 2 en 5 seconden.
- Seriele log (beide): bij een hapering van meer dan 3 seconden verschijnt "pauze: ... ms", om haperingen op te sporen.

## Nieuw in v15.67 (beide)

- Pac-Man-modus: fout opgelost waarbij de tijd op het scherm bleef staan (bijvoorbeeld 00:38 terwijl het al 00:39 was), tot je van modus wisselde. Pac-Man start alleen in seconde 56 t/m 58; was de klok precies dan even bezig (netwerk, MQTT, weer ophalen), dan werd de nieuwe tijd nooit getekend. Nu wordt de tijd in dat geval meteen bijgewerkt.

## Nieuw in v15.66 (alleen CYD)

- LED-kleur kiezen op de webpagina (Klok > Weergave, "LED-kleur"): amber (standaard), rood, groen (zoals de Sure-panelen), warm wit, ijsblauw, cyaan, paars, roze, goud en regenboog. De LED's die uit staan krijgen dezelfde kleur, maar zwak. Lijst en tekst boven de klok volgen de gekozen kleur.
- Bewaard in het CYD-blok; de tekst boven de klok uit v15.63 blijft na de update behouden.

## Nieuw in v15.65 (beide)

- Firmware-update via de webpagina weigert een .bin voor het andere board. De klok controleert het begin van het bestand (startadres, op de CYD ook de app-beschrijving) voordat er iets geschreven wordt. Bootloader- en merged-bestanden worden ook geweigerd.
- De webpagina waarschuwt vooraf als de bestandsnaam bij het andere board lijkt te horen.

## Nieuw in v15.64 (beide)

- Pac-Man-modus: een spookje dat naar links kijkt, kijkt niet meer scheel. De pupillen schuiven nu samen naar links, net zoals ze bij "kijkt rechts" al deden.

## Nieuw in v15.63 (alleen CYD)

- Eigen tekst boven de klok, in te stellen op de webpagina (Klok > Weergave, "Tekst boven de klok"). Standaard "Pong", maximaal 20 tekens, leeg = geen tekst. De tekst staat horizontaal en verticaal gecentreerd in de lege ruimte boven de lijst.
- Het naambordje in de lijst uit v15.61 is weg; de lijsten zien er weer uit zoals in v15.58.

## Nieuw in v15.62 (beide)

- Firmware-update via de webpagina: een voortgangsbalk met percentage tijdens het uploaden. Zonder JavaScript werkt het formulier zoals voorheen.

## Nieuw in v15.61 (alleen CYD)

- Naambordje "Pong" in de bovenrand van de lijst. Vervangen in v15.63.

## Nieuw in v15.60 (alleen CYD)

- Voortgangsbalk op het scherm bij een firmware-update via de webpagina werkt nu ook op de CYD.

## Nieuw in v15.59 (alleen CYD)

- Standaardnaam "Pong CYD", adres `pongcyd.local`. Bovenaan de webpagina staat de kloknaam met daarachter "CYD" en het versienummer.

## Nieuw in v15.58 (alleen CYD)

- Kies een lijst rond de klok op de webpagina (Klok > Weergave, "Lijst om de klok"): geen, dunne lijn, dubbele lijn, houten lijst, metalen lijst of LED-paneel. De keuze wordt meteen getekend en bewaard.

## Een sketch voor Wemos en CYD (na v15.57)

- Dezelfde sketch werkt nu op de Wemos D1 mini (ESP8266) en op de CYD (ESP32-2432S028R, 2,8" 320x240 met touch). Het board dat je in de Arduino IDE kiest bepaalt de versie. Op de CYD tekent het scherm de 48x16 LED's na; touch op de linkerhelft is knop A, op de rechterhelft knop B. De BOOT-knop telt in het startscherm als A+B (fabrieksreset).
- CYD-fixes: lege webpagina na inloggen en WiFi-gegevens kwijt na een herstart.
- Nieuw: `tools/maak_bin.bat` maakt van de GitHub-zip een .bin voor de webupdate (CYD en/of Wemos), met de arduino-cli die bij de Arduino IDE 2 zit. Uitleg in `tools/README.md`.

## Nieuw in v15.57

- Slaapstand "Gedimd (klok blijft zichtbaar)": alle modi blijven nu gewoon bewegen. Eerder stonden Pac-Man (eet-animatie, kopjes, spookjes), Snake, Life, Lava, Tetris, de icoontjes van Kerst, Weer en MQTT-waarden en het knipperen van de Pong-score stil in de slaapperiode. Bij "scherm uit" en "klok klein" verandert er niets. De instelling "Icoontjes bewegen: nooit" blijft gelden.

## Nieuw in v15.56

- Pac-Man-modus: af en toe piept een kopje van een spookje of Pac-Man in een vakje van het doolhof, onderin of bovenin (ongeveer eens per minuut). Het komt het vakje in, loopt heen en weer en keert om bij de wand. Het spookje blijft bij elke wand even staan en kijkt links en rechts om zich heen; in de vakjes boven hangt het spookje op zijn kop.
- Bij ongeveer 5 van de 60 minuutwissels per uur loopt er een spookje achter Pac-Man aan terwijl hij de tijd opeet.
- Tussenversies v15.53 t/m v15.55 waren stappen naar deze wijziging. Getest op een echte klok.

## Nieuw in v15.52

- Fout opgelost: de "Meedoen met random"-schakelaars van Snake, Kerst, MQTT, Weer, Life, Lava en Tetris (modus 10 t/m 16) bleven niet staan. Het random-masker bewaarde maar 10 bits (v15.51: nu 17, in het opslagformaat zonder wijziging) en de live-script op de webpagina verstuurde alleen de eerste 10 schakelaars (v15.52: alle 17).
- De lijst voor de random-keuze had ruimte voor 10 modi; die is nu groot genoeg voor alle modi.
- Na de update staan de nieuwe modi uit in random; zet ze zelf aan.

## Nieuw in v15.50

- Nieuwe modus **Tetris** (modusnummer 16, Setup is nu 17): een zelfspelend Tetris-veld van 20 x 15 in een kader (lijn links, rechts en onderaan), de tijd rechts in grote cijfers. De computer kiest per blokje rotatie en plek; volle rijen knipperen en verdwijnen.
- Elke minuut is een spel dat op de echte Tetris-manier eindigt: vanaf seconde 12 stapelt de computer gelijkmatig zonder rijen te sluiten en regelt het tempo zo bij dat de stapel in het midden rond seconde 56-58 de bovenkant haalt. Past een nieuw blokje niet meer (top-out), dan is het game over: het veld knippert 3 keer en blijft staan tot de minuutwissel, waarna de nieuwe tijd verschijnt, het veld opruimt en een nieuw spel begint.
- Getest in een computersimulatie van de volledige firmware (ruim 90 minuten, AddressSanitizer), nog niet op een echte klok.
- Tussenversies v15.46 t/m v15.49 waren eerdere stappen naar deze modus (toen nog "Blokken" genoemd).

## Nieuw in v15.45

- Portal weer op een pagina (WiFi en instellingen samen, zoals in v15.27); de aparte "Setup"-pagina uit v15.43 en het geheugenveld op de pagina zijn teruggedraaid. De geheugenmelding blijft in de seriele log.

## Nieuw in v15.44

- Kleinere firmware: de foutopsporingsteksten van de WiFiManager-bibliotheek zijn weggelaten (bouwen met de extra optie `-DWM_NODEBUG`, bijvoorbeeld `--build-property "compiler.cpp.extra_flags=-DWM_NODEBUG"`). Dat scheelt ruim 10 kB flash. Zonder die optie werkt alles hetzelfde, alleen is het bestand groter.

## Nieuw in v15.43

- Portal: de velden (tijdzone, NTP, 12/24 uur, helderheid, portalwachtwoord) staan nu op een eigen pagina "Setup", naast "Configure WiFi". Zo blijft elke pagina klein genoeg voor het werkgeheugen en verschijnen de velden ook na een reset.

## Nieuw in v15.42

- Minder werkgeheugen in gebruik: formaatteksten (snprintf/printf), seriele meldingen, MQTT-namen en korte webpagina's staan nu in flash in plaats van in RAM. Vast RAM-gebruik ging van 70% naar ongeveer 62%, wat meer ruimte laat voor de portal en de webserver.
- Fabrieksreset wist nu ook de weerinstellingen (bron, plaats, MQTT-topics).
- De portalpagina toont het vrije geheugen (voor het opsporen van ontbrekende velden) en de seriele log doet dat ook.

## Nieuw in v15.41

- Eerste keer zonder portalwachtwoord: de webpagina toont nu zelf een formulier om een portalwachtwoord te kiezen (8-63 tekens), in plaats van te verwijzen naar de WiFi-portal. Zo kom je ook binnen als de portal de velden niet toont. Werkt alleen zolang er nog geen wachtwoord is.

## Nieuw in v15.40

- Weer (internet): fout opgelost. De klok las maar 160 tekens van het antwoord en bleef dus in de kopregels van wttr.in steken, waardoor er alleen streepjes kwamen. Nu worden de kopregels overgeslagen. Op de webpagina (vouw "Weer-modus") staat nu "Laatste poging" met wat er gebeurde (bijv. ok, geen verbinding, HTTP 301, onbekend antwoord).

## Nieuw in v15.39

- Drie nieuwe modi (na MQTT): Weer, Life en Lava.
- Weer: links een bewegend weericoontje (zon, maan, wolk, half bewolkt, regen, hoosbui, sneeuw, onweer, mist), rechts de klok en daaronder de temperatuur. Bron kies je op de webpagina (vouw "Weer-modus") of in Home Assistant (select "Weerbron"): Home Assistant/MQTT (topic voor temperatuur en voor weertoestand, bv. rainy/sunny/cloudy) of Internet (wttr.in via gewone HTTP, elke 15 minuten, plaats instelbaar).
- Life: Conway's Game of Life over het hele scherm, de tijd staat er altijd bovenop; bij stilstand of uitsterven begint een nieuw patroon.
- Lava: een lavalamp met vier samensmeltende blobs, de tijd staat er leesbaar in het midden.
- Setup heeft nu modusnummer 16.

## Nieuw in v15.38

- Nieuwjaarsmelding: precies op 1 januari 00:00 vuurwerk (ongeveer 20 s) en daarna de lopende tekst GELUKKIG NIEUWJAAR <jaar>; daarna elk heel uur op 1 januari een kortere versie (ongeveer 30 s). Aan/uit in de webpagina (Weergave) en in Home Assistant (schakelaar "Nieuwjaarsmelding"), met een testknop ("Test nieuwjaar" / "Test nieuwjaarsmelding"). Standaard aan. In de slaapstand alleen als "meldingen tonen tijdens slaapstand" aanstaat. Zit ook in de back-up ("nieuwjaar").

## Nieuw in v15.37

- Kerst-modus: de lichtjes in de boom twinkelen niet meer. Het zijn nu vaste gaatjes (weggelaten ledjes) in de boom, zodat het rustig blijft. Alleen de sneeuw beweegt nog.

## Nieuw in v15.36 / v15.35

- Snake speelt nu echt: de slang eet appeltjes en wordt steeds langer (tot 40). Drie seconden voor de nieuwe minuut (vanaf seconde 57) loopt hij tegen zijn eigen lijf aan, "gaat af" en knippert tot de nieuwe minuut begint. Dan komt de nieuwe tijd en begint een nieuw spel met een korte slang.

## Nieuw in v15.34

- MQTT-modus: elke van de 4 waarden heeft een **Aan/uit**-schakelaar; alleen waarden die aan staan komen aan bod. Het **wisselinterval** (2-255 seconden, standaard 4) bepaalt hoe lang een waarde blijft staan voor de volgende komt, in vaste volgorde 1-2-3-4 of (schakelaar **Willekeurige volgorde**) willekeurig. Bij scrollen blijft een tekst in elk geval tot hij een keer helemaal voorbij is. In Home Assistant: 4 schakelaars "MQTT waarde 1-4", "MQTT wisselinterval" en "MQTT willekeurige volgorde" (33 entiteiten). Instellingen van v15.33 blijven bewaard (alle waarden staan dan aan).

## Nieuw in v15.33

- MQTT-modus opnieuw ingedeeld: de kleine klok staat rechtsboven en links ervan het label (**Prefix**, max 7 tekens, in het kleine lettertype); daaronder de waarde met **Suffix** (de tekst achter de waarde).
- Weergave **Klein** (12 tekens op regel 2) of **Scrollend** (grote letters; tekst langer dan 8 tekens loopt door het scherm, met instelbare snelheid in pixels per seconde). Instellen op de webpagina en in Home Assistant (select "MQTT weergave", number "MQTT scrolsnelheid"; nu 27 entiteiten).
- De instellingen van v15.32 worden overgenomen (de oude "tekst ervoor" wordt de Prefix en past tot 5 tekens).

## Nieuw in v15.32

- MQTT-modus: per waarde (4 stuks) stel je op de webpagina (Home Assistant (MQTT) > MQTT-modus: waarden) een eigen **topic** in waarop de klok luistert, met **tekst ervoor en erna**, een optionele **JSON-sleutel** en het aantal **decimalen**. De payload wordt live onder de klok getoond (bijv. `Nu 1234 W`). Waarden op een eigen topic verouderen niet. De topics `<voorvoegsel>/waardeN/set` blijven werken.

## Nieuw in v15.31

- Het MQTT-voorvoegsel van de klok (`pongklok_xxxxxx`, hangt af van de chip) staat nu op de webpagina (Status en onder Home Assistant (MQTT)) en in Home Assistant als sensor "MQTT-voorvoegsel" (diagnostisch). 25 entiteiten.

## Nieuw in v15.30

- Nieuwe modus **MQTT** (modus 12, Setup is nu 13): de kleine klok bovenaan en daaronder een waarde die je via MQTT instuurt, bijvoorbeeld de buitentemperatuur. Topics: `<voorvoegsel>/waarde1/set` t/m `waarde4/set` met een tekst van maximaal 8 tekens (bijv. `21.5�C`). Bij meer waarden wisselen ze elke 4 seconden; een lege tekst haalt een waarde weg; een waarde die 30 minuten niet vernieuwd is verdwijnt vanzelf. Zonder waarden staat de klok in het midden.

## Nieuw in v15.29

- Nieuwe modus **Kerst** (modus 11, Setup is nu 12): links een kerstboom met twinkelende lichtjes, rechts de kleine klok, en over het hele scherm valt sneeuw. Sneeuw blijft onderaan liggen als een laagje (maximaal 2 rijen) en smelt na een tijdje weer weg. Beweegt alleen als de icoontjes mogen bewegen (instelling "Icoontjes bewegen"); de tijd klopt altijd. Ook te kiezen in web en Home Assistant.

## Nieuw in v15.28

- Nieuwe modus **Snake** (modus 10, Setup is nu 11): de kleine klok in het midden en eromheen een slang die appeltjes opeet en daarvan langer wordt. Is hij vol, dan krimpt hij en begint het opnieuw. Beweegt alleen als de icoontjes mogen bewegen (instelling "Icoontjes bewegen"); de tijd klopt altijd. Ook te kiezen in web en Home Assistant.

## Nieuw in v15.27

- Op de klok (knop A, modi wisselen): keuze **Adres** tussen Pac-Man en Setup, toont het IP-adres ~8 seconden zonder herstart.

## Nieuw in v15.26

- Pac-Man-modus (uurwisseling): na de botsing loopt de winnaar (Pac of spook) het scherm volledig uit, in plaats van halverwege te verdwijnen.

## Nieuw in v15.25

- Matrix-modus: 5 seconden intro met echte Matrix-tekens (katakana-stijl, spaarzaam), daarna weer de klassieke puntjes-regenklok zoals in v15.21.

## Nieuw in v15.24

- Matrix-modus: regen veel ijler (minder stromen, kortere staarten, meer ruimte tussen tekens).

## Nieuw in v15.23

- Matrix-modus: de regen gebruikt echte Matrix-achtige tekens (katakana-stijl) in plaats van alleen puntjes; ontcijferen van de tijd ook met die tekens.
- Pac-Man-modus: na elke wissel (zeker bij een nieuw uur) wordt de tijd opnieuw uit de RTC gezet, zodat nooit een verkeerd uur blijft staan.

## Nieuw in v15.22

- Matrix-modus: bij het starten eerst ~3 seconden volle Matrix-regen over het hele scherm (met flitsende tekens), daarna ontcijfert de tijd in het midden.

## Nieuw in v15.21

- Random: per modus in- of uitschakelen welke modi meedoen (web: checkboxes; Home Assistant: tekstveld met kommagescheiden namen). Standaard alle modi.

## Nieuw in v15.20

- Random-interval: compactere invoervelden op de webpagina; minimum verlaagd naar 1 minuut (was 15).

## Nieuw in v15.19

- Random-interval als uren:minuten (zoals de timer), minimaal 15 minuten en maximaal 24 uur. Op de webpagina en via Home Assistant (MQTT-number in minuten). Standaard 3:00. De modus wisselt op minuuttniveau.

## Nieuw in v15.18

- Random-modus: interval is instelbaar (elk uur tot elke 24 uur) op de webpagina en via Home Assistant (MQTT-select "Random-interval"). Standaard elke 3 uur.

## Nieuw in v15.17

- Pac-Man-modus: de nieuwe tijd wordt in dezelfde richting getekend als Pac-Man at (van links naar rechts of van rechts naar links).

## Nieuw in v15.16

- Optie **Datum automatisch tonen** (om de 10-15 minuten): aan/uit op de webpagina (Klok → Weergave) en via Home Assistant (MQTT-switch "Datum automatisch tonen"). Standaard aan. Handmatig tonen met knop B of de knop "Toon datum" blijft altijd werken.

## Nieuw in v15.15

- Pac-Man-modus: Pac-Man eet de tijd op *vóór* de minuutwisseling (rond seconde 50), daarna ~5 seconden lege gangen, en de nieuwe tijd wordt precies bij de nieuwe minuut getekend.
- Bij de overgang van :59 naar :00 komt er een spookje van de andere kant. Soms eet Pac-Man het spookje, soms wordt Pac-Man opgegeten en sterft hij (met sterf-animatie).
- Invader-modus: de oude figuurtjes (robot, eend, raket) zijn vervangen door de drie klassieke Space Invaders (squid, crab, octopus), elk met twee animatieframes.

## Nieuw in v15.13

- Nieuwe modus "Pac-Man" (toen nog "Doolhof"): de kleine klok midden in een doolhof. Bij elke nieuwe minuut komt Pac-Man binnen en eet de punten van de tijd op; 5 seconden nadat hij uit beeld is worden de punten van de nieuwe tijd een voor een getekend. Af en toe komt er een spookje door de opening naar binnen. In de slaapperiode verandert de tijd zonder animatie.

## Nieuw in v15.12

- Nieuwe modus "Domino": drie dominostenen. Links het uur (1-12), dan de tientallen minuten en de minuten. Het totaal aantal stippen op een steen is het getal (bijv. 5 = 3 + 2 stippen). Het uur is altijd 12-uurs.

## Nieuw in v15.11

- Home Assistant: keuzelijst "Slaapstand soort" (scherm uit, gedimd, klok klein), zelfde als op de webpagina.

## Nieuw in v15.10

- Webpagina, Slaapstand: elke wijziging werkt meteen; de knop "Opslaan" is weg.

## Nieuw in v15.9

- Webpagina, Klok > Weergave: elke keuze werkt meteen; de knop "Toepassen" is weg.

## Nieuw in v15.8

- "Icoontjes bewegen" is een keuzelijst (nooit, buiten de slaapperiode, altijd), op de webpagina en in Home Assistant.

## Nieuw in v15.7

- Home Assistant: keuzelijst "Speciale dagen tonen" (niet, elke 5 of 10 minuten, elk kwartier, elk half uur, elk uur).

## Nieuw in v15.6

- Webpagina: de statuslabels bovenaan zijn klikbaar. WiFi gaat naar Systeem > Status, NTP naar Tijd > Synchronisatie en Home Assistant naar Systeem > Home Assistant (MQTT).

## Nieuw in v15.5

- Webpagina: sta je in het veld van "Melding versturen" of bij een speciale dag, dan verschijnt onderaan een balk met de icoontjes, getekend zoals op de klok. Een tik zet het icoontje op de plek van de cursor.
- Typ `{` en een paar letters: passende icoontjes worden voorgesteld (tik, Enter of Tab; pijltjes omhoog/omlaag kiezen). Esc sluit de balk.
- Past een icoontje niet meer in het veld, dan staat dat in de balk.

## Nieuw in v15.4

- Webpagina: de helderheid wordt meteen toegepast als je de schuif loslaat, zonder "Toepassen". De andere instellingen in dat blok pas je nog toe met "Toepassen".

## Nieuw in v15.3

- Webpagina (Systeem > Status): signaalstaafjes bij het WiFi-signaal. Groen: -60 dBm of sterker (4, uitstekend) en tot -67 (3, goed); oranje: tot -75 (2, matig); rood: zwakker (1, slecht). Ververst elke minuut mee met de tijd.

## Nieuw in v15.2

- Speciale dagen instellen in Home Assistant, via het veld "Speciale dag invoeren" op de apparaatpagina:
  - `30-11 Pieter is jarig {cadeau}` voegt de dag toe, of wijzigt hem als de datum al bestaat.
  - `30-11` zonder tekst wist die dag.
- Sensor "Speciale dag antwoord" meldt wat er gebeurd is. Sensor "Speciale dagen" toont het aantal; de hele lijst staat in het attribuut `dagen`.
- Via Home Assistant is er een regel per datum (de webpagina kan er meer per datum).
- De kop van de webpagina toont de naam van de klok met de firmwareversie.

## Nieuw in v15.1

- De webpagina belast de klok veel minder: tijd ophalen bij openen en daarna eens per minuut, nooit twee verzoeken tegelijk, na een mislukte poging steeds langer wachten (15 s tot 2 min). Na elk antwoord wordt de verbinding gesloten.
- Is de klok niet bereikbaar, dan worden NTP en Home Assistant grijs.
- Nieuwe knop "Klok herstarten" in Home Assistant (werkt ook als de webpagina niet reageert; de eerste 10 s na het verbinden doet hij niets).

## Nieuw in v15.0

- Nieuwe webpagina: bovenaan een klok die per seconde meeloopt (de tijd van de klok zelf) met de status van WiFi, NTP en Home Assistant.
- Vier tabbladen: Klok, Meldingen, Tijd en Systeem. Weinig gebruikte blokken zijn ingeklapt; aan/uit zijn schakelaars; icoontjes zet je met een tik in de melding.

## Nieuw in v14.12

- Hersteld: bij Pong kon de stand een minuut achterblijven (twee fouten uit de originele code): de bal ging al uit op seconde 59, of het batje dat moest missen raakte de bal op hoogte 8 toch.

## Nieuw in v14.11

- Home Assistant: sensor "Kloktijd" (datum en tijd van de klok, elke minuut bijgewerkt) en "Tijdzone" (bij Diagnose).
- Knop "NTP sync" in Home Assistant en op de webpagina (onder Status). Maximaal 1 keer per 15 seconden.

## Nieuw in v14.10

- Webpagina (Status): "Laatste NTP" en "Volgende NTP" met datum en tijd.
- Home Assistant: sensoren "NTP laatste sync" en "NTP volgende sync" (bij Diagnose op de apparaatpagina). Bij geen WiFi of een mislukte poging is de volgende keer "onbekend".
- De klok haalt de tijd elk uur op (NTP_INTERVAL_MS in config.h).

## Nieuw in v14.9
- Optie **Pong knipper op score**: na een punt knippert het nieuwe getal van de scorende kant
  3 keer (meestal de minuten; op het hele uur de uren). Daarna gaat de volgende bal pas weg.
- Aan/uit op drie plekken: webpagina (Klok), Home Assistant (schakelaar "Pong knipper op score")
  en het knoppenmenu (Setup > Knipper). Standaard uit; zit ook in de back-up.
- Tijdens de slaapperiode knippert er niets.

## Nieuw in v14.8
- Bovenste regel van het timerscherm (ook bij "TIJD"): "TIMER" links en rechts de tijd als uu:mm,
  met een stilstaande dubbele punt. Eerder stonden uren en minuten aan weerszijden van "TIMER".

## Nieuw in v14.7
- HT_BIT_DELAY_US staat standaard op 3 (was 5): het display wordt sneller aangestuurd. Geeft het
  beeld storingen, zet de waarde in config.h dan hoger.

## Nieuw in v14.6
- **Bewegende icoontjes** in meldingen en bij speciale dagen: de bel luidt, het hart klopt, de auto
  rijdt voorbij, enzovoort (lus van 2,4 s, bij grote en kleine letters). Bij "TIJD" luiden de
  belletjes.
- Keuze op de webpagina (Meldingen > Icoontjes bewegen) en in Home Assistant: nooit, buiten de slaapperiode (standaard)
  of altijd. Zit ook in de back-up.
- Alleen bij "altijd" bewegen de icoontjes ook in de slaapperiode.
- Instellingen blijven geldig.

## Nieuw in v14.5
- Slaapsoort Scherm uit: in plaats van een puntje in het midden (2x2) brandt nu precies 1 punt in de
  rechteronderhoek.

## Nieuw in v14.4
- **Alle tijdzones** op de webpagina (Tijdbron): 142 keuzes met de namen en volgorde van Windows.
  De regels voor zomer- en wintertijd komen uit tzdata 2026.6; verandert een land zijn regels, dan is
  een nieuwe versie nodig.
- De portal toont een korte lijst (19 veelgebruikte zones plus je huidige keuze): voor de hele lijst is
  daar te weinig geheugen.
- Je gekozen tijdzone en andere instellingen blijven geldig.
- Groenland: de overgang naar zomertijd valt een uur later dan officieel (1 nacht per jaar).
- Havana: Cuba houdt eenmalig de zomertijd tot 7 november 2027. Tot half maart 2027 loopt de klok daar
  een uur achter.

## Nieuw in v14.3
**Icoontjes** in meldingen, in de Meldingtekst en bij speciale dagen. Zet de naam tussen accolades
(`{bel} Deurbel`) of gebruik de emoji (`🔔 Deurbel`). Een onbekende naam verschijnt als gewone tekst.

| Code | Icoontje | Emoji |
|---|---|---|
| `{bel}` | belletje | 🔔 |
| `{hart}` | hart | ❤️ |
| `{mail}` | envelop (ook `{envelop}`, `{post}`) | ✉️ 📧 |
| `{smiley}` | blij gezicht (ook `{blij}`) | 🙂 😀 |
| `{sip}` | sip gezicht (ook `{verdrietig}`) | 🙁 😢 |
| `{huis}` | huis (ook `{thuis}`) | 🏠 |
| `{telefoon}` | telefoonhoorn (ook `{tel}`) | 📞 📱 |
| `{letop}` | waarschuwing (ook `{let op}`, `{waarschuwing}`) | ⚠️ |
| `{vink}` | vinkje (ook `{ok}`) | ✅ ✔️ |
| `{kruis}` | kruis (ook `{fout}`) | ❌ |
| `{ster}` | ster | ⭐ |
| `{muziek}` | muzieknoot | 🎵 |
| `{koffie}` | kop koffie | ☕ |
| `{cadeau}` | cadeau (ook `{taart}`) | 🎁 🎂 |
| `{zon}` | zon | ☀️ |
| `{regen}` | regenwolk (ook `{wolk}`) | 🌧️ ☁️ |
| `{auto}` | auto | 🚗 |
| `{was}` | wasmachine | 🧺 👕 |
| `{vuilnis}` | prullenbak (ook `{afval}`) | 🗑️ |
| `{eten}` | vork en mes | 🍴 🍽️ |

- Bij grote letters is een icoontje 7x7 punten, bij kleine letters 5x5. Het telt als twee letters.
- Bij "TIJD" (timer afgelopen) staat links en rechts een belletje.
- Voorbeeld in een automatisering:

  ```yaml
  - action: notify.send_message
    target:
      entity_id: notify.pong_klok_melding
    data:
      message: "{was} De was is klaar"
  ```
- Instellingen blijven geldig.

## Nieuw in v14.2
- Verbinden met WiFi gaat nu op dezelfde manier als in de portal. Bij het opstarten wacht de klok
  30 s, met halverwege een tweede poging; daarna blijft hij het elke minuut opnieuw proberen.
- Lukt het niet, dan staat er 6 s "GEEN WIFI" met de reden en de foutcode:
  NIET GEZIEN (netwerk niet gevonden), SLEUTEL FOUT (meestal wachtwoord of zwak signaal),
  GEWEIGERD (access point weigert), SIGNAAL WEG, TE TRAAG (geen antwoord of geen IP-adres).

## Nieuw in v14.1
- Tijdens de timer blijft de klok zichtbaar in de bovenste regel (indeling aangepast in v14.8).
  Kort op een knop drukken doet niets meer; 1,5 s vasthouden stopt de timer.
- De kookwekker heet nu **Timer**. Bestaande entiteit-ID's in Home Assistant blijven gelijk.
- Nieuw in Home Assistant: **Timer seconden**, om een timer van elders te volgen (bijv. Alexa).
  Voorbeeld met de integratie Alexa Media Player (pas de twee entiteit-ID's aan):

      alias: Alexa-timer op de Pong Klok
      mode: restart
      triggers:
        - trigger: state
          entity_id: sensor.keuken_next_timer
          to:
      actions:
        - variables:
            t: "{{ as_timestamp(states('sensor.keuken_next_timer'), 0) }}"
            s: "{{ (t - as_timestamp(now())) | round(0) | int }}"
        - action: number.set_value
          target:
            entity_id: number.pong_klok_timer_seconden
          data:
            value: "{{ s if 0 < s <= 10800 else 0 }}"

## Nieuw in v14
- **Updaten via WiFi:** webpagina > Firmware bijwerken > kies een `.bin` > Update. Instellingen blijven bewaard.
  Een `.bin` maak je in de Arduino IDE met Sketch > Export Compiled Binary (map `build`).
  **Na het flashen via USB eerst de stroom er even af halen**, anders kan de herstart na de eerste
  update blijven hangen (bekende ESP8266-eigenschap).
- **Back-up:** instellingen downloaden als tekstbestand en terugzetten, ook op een andere klok.
  Zonder wachtwoorden; de naam wordt alleen overgenomen als je dat aanvinkt.
- **Kookwekker** (1 s t/m 180 min): via de webpagina, of in Home Assistant met "Kookwekker" (minuten,
  0 = stoppen). Knop kort = 5 s de tijd, 1,5 s vasthouden = stoppen. Is de tijd om, dan 60 s "TIJD" met
  knipperende rand; "Kookwekker klaar" staat dan aan. De klok heeft geen geluid. Niet bewaard na herstart.

       - action: number.set_value
         target:
           entity_id: number.pong_klok_kookwekker
         data:
           value: 10

## Nieuw in v13.2
- Tijdzone kiezen uit een lijst, met een vinkje voor automatische zomer-/wintertijd (webpagina en portal).
  Er hoeft geen technische (POSIX) tekst meer ingevuld te worden.

## Nieuw in v13.1
- **Matrix**-modus: digitale regen met de tijd in het midden; nieuwe cijfers "ontcijferen" zich.
  Snelheid: `MATRIX_FRAME_MS` in config.h (hoger = rustiger).

## Nieuw in v13
- **Eigen naam per klok** (webpagina > Naam van de klok). "Keuken" geeft in Home Assistant het apparaat
  Keuken en het adres http://pongklok-keuken.local. Zonder naam: Pong Klok en http://pongklok.local.
  Al bestaande entiteit-ID's in Home Assistant veranderen niet mee.
- **Vier meldingsstijlen**, te kiezen op de webpagina en in Home Assistant (Meldingstijl):

  | Stijl | Rand | Tekst |
  |---|---|---|
  | Knipperen | geen | knippert |
  | Rand | brandt | brandt |
  | Rand + knipperende tekst | brandt | knippert |
  | Knipperende rand | knippert | brandt |

  Binnen de rand passen 1 regel grote letters (7 tekens) of 2 regels kleine letters (11 tekens).
- **Meldingtekst**: typ in Home Assistant een melding op de apparaatpagina en druk op Enter.

Stijl kiezen en melden vanuit een automatisering (controleer de entiteitnamen):

       - action: select.select_option
         target:
           entity_id: select.pong_klok_meldingstijl
         data:
           option: "Knipperende rand"
       - action: notify.send_message
         target:
           entity_id: notify.pong_klok_melding
         data:
           message: "Eten!"

## Nieuw in v12.3
- Slaapsoort Scherm uit: het puntje in het midden knippert niet meer.

## Nieuw in v12.2
- Klok klein: de dubbele punt knippert niet meer.

## Nieuw in v12.1
- Modus Cijfers: de dubbele punt knippert nu per seconde, net als bij Invader.
- Slaapsoort **Klok klein**: kleine cijfers op de laagste helderheid (instellen op de webpagina).

## Nieuw in v12
- **Invader**-modus: tijd bovenin, onderin loopt een figuurtje (robot, eend of raket) heen en weer.
- **Slaapstand**: scherm uit met een stil puntje, gedimd of klok klein. Instellen via de webpagina of Setup > Slaap.
- **Speciale dagen**: tot 20 datums met eigen tekst (max. 36 tekens).
- **Webinterface**: http://pongklok.local of het IP-adres (Setup > Adres). Gebruiker `admin`,
  wachtwoord = je portalwachtwoord. WiFi blijft daarom nu aan.
- **Home Assistant** via MQTT (uit zolang er geen broker is ingevuld).
- Hersteld: de menu's Tijd en Licht konden een watchdog-reset geven; de modus Cijfers schreef buiten het
  beeldgeheugen.

## Home Assistant
1. Installeer in Home Assistant de app Mosquitto broker en de MQTT-integratie; maak een gebruiker voor de klok.
2. Vul op de webpagina van de klok broker (IP-adres), poort 1883, gebruiker en wachtwoord in.
3. Het apparaat **Pong Klok** verschijnt vanzelf met: Melding, Modus, Helderheid, Random, Slaapstand, Toon datum.
4. Melding sturen vanuit een automatisering:

       action: notify.send_message
       target:
         entity_id: notify.pong_klok_melding
       data:
         message: "De wasmachine is klaar"

   Controleer de naam van de entiteit in Home Assistant. De melding: scherm leeg, 30 seconden knipperen,
   terug naar de modus. Een knop drukt hem weg; een nieuwe melding vervangt de oude.
   Lange meldingen (tot 144 tekens) wisselen per pagina; accenten worden weggelaten.

## Installeren
1. Arduino IDE, Boards Manager: "esp8266 by ESP8266 Community", board "LOLIN(WEMOS) D1 R2 & mini".
2. Library Manager: installeer **WiFiManager** van **tzapu** (getest met compileren: 2.0.17)
   en **PubSubClient** van **Nick O'Leary** (2.8).
3. Map `pongclock_esp8266` openen en uploaden. Er hoeven geen WiFi-gegevens in de code.

## Eerste keer
Het scherm toont `WIFI AP / PONGCLOCK-SETUP`. Verbind met je telefoon met het netwerk
**PongClock-Setup**; de instelpagina opent vanzelf (anders: http://192.168.4.1).
Kies "Configure WiFi", vul je netwerk en wachtwoord in, kies een **portalwachtwoord**
(minimaal 8 tekens) en sla op. Knop A of B sluit de portal; na 3 minuten zonder
activiteit sluit hij vanzelf.

## Startscherm
Knoppen NIET vasthouden bij het inschakelen (D3/D4 zijn opstartpinnen). Wacht op het scherm.

| 3 seconden vasthouden | Actie |
|---|---|
| A | Setupmenu |
| B | WiFi wissen en portal openen (wachtwoord en instellingen blijven) |
| A + B | Fabrieksreset: alles wissen en herstarten |

Wachtwoord vergeten? Doe de fabrieksreset.

## Goed om te weten
- Tijd: NTP (ververst elk uur). Blijft NTP 2,5 uur uit, dan volgt de klok de DS3231 (als die er is) en
  probeert hij elke 5 minuten opnieuw. De klok werkt ook zonder WiFi en zonder Home Assistant.
- Instellingen van v11 blijven behouden (niet kiezen voor "Erase Flash: All Flash Contents").
  Ga je terug naar een oudere versie, dan gaan de nieuwe v12-instellingen verloren.
- De webpagina gebruikt gewoon http: gebruik hem alleen in je eigen netwerk en zet poort 80 niet open naar internet.
- Alles wissen kan alleen op de klok zelf (A + B bij het opstarten).
- Vul je in de portal een verkeerd WiFi-wachtwoord in, dan wordt dat wel opgeslagen:
  probeer opnieuw in de portal, of gebruik later B of Setup > WiFi.
- Staan er van een eerdere sketch nog WiFi-gegevens op de D1 mini, dan opent de portal niet
  vanzelf en is er nog geen portalwachtwoord: doe eerst de fabrieksreset.
- Direct na een upload via USB kan een herstart blijven hangen (bekende ESP8266-eigenschap):
  haal dan even de spanning eraf.

## Bedrading
| Functie            | D1 mini |
|--------------------|---------|
| DATA               | D7      |
| WR                 | D5      |
| CS paneel 1        | D6      |
| CS paneel 2        | D0      |
| Knop A -> GND      | D3      |
| Knop B -> GND      | D4      |
| DS3231 SDA / SCL   | D2 / D1 (optioneel) |
| Voeding panelen    | 5V (eigen voeding, GND gemeenschappelijk) |
