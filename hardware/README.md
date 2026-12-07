# Hardware

Carrier board for the Wemos D1 mini: a level shifter (74AHCT125) for DATA/WR/CS, a PTC fuse and TVS diode on the 5 V input, an I2C header for a DS3231 and two button headers.

- Board: 72 x 60 mm, 2 layers, 1.6 mm, 4 x M3 holes, through-hole parts only.
- Files: `pcb/pongclock_d1mini_gerbers.zip` (upload to a PCB manufacturer, 2 layers, no assembly), `pcb/gen.py` (the generator), `pcb/pcb-voorkant.png`, `pcb/pcb-achterkant.png`, `pcb/README.nl.md` (original notes, Dutch).
- **Status:** four boards have been built from these files and all four work. Check the Gerbers in a viewer before you order, and note that the board size is 72 x 60 mm (the Dutch notes mention 70 x 56 mm for the order form; the Gerbers rule).

**Front (top side)** and **back (bottom side)**:

<img src="pcb/pcb-voorkant.png" width="49%"> <img src="pcb/pcb-achterkant.png" width="49%">

Both together: [`pcb/preview.png`](pcb/preview.png).

## Bill of materials

| Ref | Part | Notes |
|---|---|---|
| J1, J2 | 2 x female header 1x8, 2.54 mm | D1 mini plugs in; USB side to the top edge |
| U1 | 74AHCT125 (DIP-14) + socket | not 74HC125: AHCT/HCT takes 3.3 V inputs and gives 5 V outputs |
| C1 | 100 nF ceramic | next to U1 |
| C2 | 470 uF / 10 V electrolytic | + on the square pad |
| J3 | male header 1x4 | I2C for any DS3231 module: 3V3, GND, SDA, SCL |
| K1, K2 | male header 1x2 | button A (D3) and B (D4): pin 1 = signal, pin 2 = GND |
| J9 | male header 1x2 | 5 V in, the only 5 V input. 5 V ONLY |
| F1 | PTC fuse, 2 A hold, 5.08 mm pitch | in series with the 5 V input |
| D1 | TVS diode 1.5KE6.8A (axial) | stripe (cathode) on the square pad; between 5 V and GND |
| J7 | 2-pole screw terminal, 5.08 mm | 5 V out to the panels (loop from panel 1 to 2) |
| J4 | male header 2x8 (IDC box) | data cable to the panels (daisy chain) |
| Extra | D1 mini, DS3231 module, USB-C/PD module | bought separately |

## Panel cable (16 pins)

1 CS1, 2 CS2, 3 CS3 (nc), 4 CS4 (nc), 5 WR, 6 RD (nc), 7 DATA, 8/11/13/15 GND, 9 OSC (nc), 10 SYNC (nc), 12/14/16 +5 V.

| D1 mini | Function | Via 74AHCT125 to panel cable |
|---|---|---|
| D5 | WR | pin 5 |
| D7 | DATA | pin 7 |
| D6 | CS1 | pin 1 |
| D0 | CS2 | pin 2 |
| D1 / D2 | SCL / SDA | RTC header (3.3 V) |
| D3 / D4 | button A / B to GND | |
| 5V | from the screw terminal | U1, panels (pins 12/14/16), D1 mini |

## Notes

- Check the pin order of your DS3231 module before you plug it in.
- D3 (GPIO0) and D4 (GPIO2): do not hold the buttons down while booting.
- Use only one supply at a time (USB *or* J9).
- ZS-042 RTC with a CR2032: remove the charging resistor.
- A 3.3 V data signal into 5 V panels gives garbled or faint lines, which is the reason for the level shifter. Do not skip it.
