// Typen voor het Home Assistant-scherm (hadash.ino). Staan in een header, omdat de Arduino IDE de
// functie-declaraties bovenaan de sketch zet: daar moeten deze typen al bekend zijn.
#pragma once
#if BOARD_CYD
struct HdPage { const char *title; uint16_t first; uint8_t count; uint8_t keyFirst, keyCount; uint8_t rowFirst, rowCount; };
// rij op een gemengde pagina (tegels en knoppen samen), in de volgorde van de lijst:
// kind 0 = tegels (a = eerste entiteit van de pagina, n = 1 of 2), kind 1 = knoppen (a = knoppenrij, HdKey.row)
struct HdRow { uint8_t kind, a, n; };

// knop op een knoppenpagina: tik = svc/ent/data, lang indrukken = hsvc/hent/hdata (of nullptr)
// pdata/hpdata: data van de standaard-regel van de pagina ("= dienst | entiteit | {data}"), komt voor data
struct HdKey { const char *label, *svc, *ent, *data, *hsvc, *hent, *hdata, *pdata, *hpdata; uint8_t row; };

struct HdEnt {
  char id[64];
  char name[40];
  char state[28];
  char unit[12];
  char devclass[20];
  char extra[40];              // media: titel; klimaat: hvac_action
  float bri, pos, temp, ctemp, vol;
  float nmin, nmax, nstep;     // number / input_number: grenzen en stap uit Home Assistant
  float feat;                  // supported_features (NAN = onbekend)
  time_t changed;              // laatst veranderd (last_changed, 0 = onbekend)
  unsigned long at;            // laatst opgehaald (0 = nog niet)
  uint32_t shown;              // wat er nu op het scherm staat (hash), om flikkeren te voorkomen
  bool ok;
  bool ownName;                // naam uit de lijst (na |), niet die uit Home Assistant
};

struct HdBtn { int16_t x, y, w, h; char act; const char *label; };

// plek op het scherm waar je met de hardware-pijltjes naartoe kunt (zie hd_targets())
struct HdRect { int16_t x, y, w, h; };

// wat een tik op een tegel doet (dienst in Home Assistant), zie hd_tap()
struct HdTap { const char *dom, *svc, *label; };
#endif
