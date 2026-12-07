# Pong Clock – D1 mini draagprint (v1)

![Voorkant](pcb-voorkant.png) ![Achterkant](pcb-achterkant.png)

Print v3 (met PTC en TVS): 72 x 60 mm, 2 lagen, 1,6 mm, alleen doorsteekcomponenten (zelf solderen). 4 x M3-gat in de hoeken.
Bestellen bij JLCPCB: upload `pongclock_d1mini_gerbers.zip`, 2 lagen, 70x56 mm, rest standaard (HASL, groen).
Alleen printen laten maken (geen assembly).

## Onderdelen
| Ref | Onderdeel | Opmerking |
|---|---|---|
| J1, J2 | 2 x female header 1x8, 2,54 mm | D1 mini erin; USB-kant naar de bovenrand (silk "USB") |
| U1 | 74AHCT125 (DIP-14) + 14-pins voetje | Niet 74HC125: AHCT/HCT heeft 3,3V-ingangen met 5V-uitgang |
| C1 | 100 nF keramisch, steek 2,54 | naast U1 |
| C2 | 470 uF/10V elco, 6,3 mm, steek 2,5 mm | + op het vierkante pad, links onder |
| J3 | male header 1x4, 2,54 mm (recht of haaks) | I2C voor een willekeurige DS3231-module: 3V3, GND, SDA, SCL. Verbind met jumperkabels of een haakse header op de module |
| K1, K2 | male header 1x2, 2,54 mm | knop A (D3) en knop B (D4): pin 1 = signaal, pin 2 = GND |
| J9 | male header 1x2, 2,54 mm | 5V IN, de enige 5V-ingang: steek hier je USB-C/PD-module in. ALLEEN 5V! |
| F1 | resettable zekering (PTC) 2 A hold, steek 5,08 mm (bv. MF-R200) | in serie met de 5V-ingang |
| D1 | TVS-diode 1.5KE6.8A (axiaal), streepje (kathode) op het vierkante pad | tussen 5V en GND, na de zekering |
| J7 | schroefklem 2-polig, 5,08 mm | 5V UIT voor de panelen (van paneel 1 naar 2 doorlussen) |
| J4 | male header 2x8, 2,54 mm (liefst IDC-box) | datakabel naar de panelen (daisy chain) |

## Aansluitingen
| D1 mini | Functie | via 74AHCT125 naar paneelkabel |
|---|---|---|
| D5 | WR | pin 5 |
| D7 | DATA | pin 7 |
| D6 | CS1 | pin 1 |
| D0 | CS2 | pin 2 |
| D1 / D2 | SCL / SDA | RTC-header (3,3V) |
| D3 / D4 | knop A / B naar GND | |
| 3V3 | voeding RTC | |
| 5V | van schroefklem | U1, panelen (pin 12/14/16), D1 mini |

Paneelkabel (16-pins): 1 CS1, 2 CS2, 3 CS3 (nc), 4 CS4 (nc), 5 WR, 6 RD (nc), 7 DATA, 8/11/13/15 GND,
9 OSC (nc), 10 SYNC (nc), 12/14/16 +5V.
Pinnen D0, D5, D6, D7, D1, D2, D3, D4 zijn gelijk aan de huidige `config.h`; de firmware hoeft niet te veranderen.

## Let op
- Dit ontwerp is niet in KiCad gemaakt maar gegenereerd met `gen.py` (gecontroleerd op clearance, kortsluiting en
  onderbrekingen). Er zijn vier printen van gebouwd en alle vier werken ze. Bekijk de Gerbers in een viewer (bv. JLCPCB-viewer) voordat je betaalt.
- Controleer de pinvolgorde van je DS3231-module voor je hem plaatst.
- D3 (GPIO0) en D4 (GPIO2): niet indrukken tijdens het opstarten.
- Voed niet tegelijk via USB en schroefklem zonder de D1 mini-diode te kennen; 1 voeding tegelijk is veilig.
- Heeft je RTC-module een oplaadschakeling (ZS-042) en gebruik je een CR2032? Haal dan het oplaadweerstandje weg.
