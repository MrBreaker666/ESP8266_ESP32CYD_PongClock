# Home Assistant-dashboard

Kant-en-klare dashboards voor de Pong Clock, met alleen standaardkaarten van Home Assistant (geen HACS of extra kaarten nodig).

| Bestand | Voor | Standaardnaam klok | Entiteiten beginnen met |
|---|---|---|---|
| `dashboard_cyd.yaml` | CYD (ESP32-2432S028R) | Pong CYD | `pong_cyd_` |
| `dashboard_wemos.yaml` | Wemos D1 mini | Pong Klok | `pong_klok_` |

Op het dashboard staan: modus, helderheid, random en slaapstand, datum tonen, een melding typen en de meldingstijl, de timer, de weergave-instellingen, speciale dagen (met de lijst), de MQTT-waarden en een diagnoseblok (kloktijd, NTP, tijdzone, MQTT-voorvoegsel, firmwareversie, link naar de webpagina, NTP-sync en herstarten).

## Voorwaarden

- De klok is via MQTT gekoppeld (webpagina, tabblad Systeem, Home Assistant (MQTT)) en staat in Home Assistant onder Instellingen > Apparaten en diensten > MQTT.
- Home Assistant 2024.8 of nieuwer (sectie-weergave, tegelkaarten met schuif/keuzeknoppen en de actie `perform-action`).

## Importeren

1. Instellingen > Dashboards > **Dashboard toevoegen** > **Nieuw dashboard vanaf nul**. Geef het een naam, bijvoorbeeld *Pong Clock*.
2. Open het nieuwe dashboard, klik rechtsboven op het potlood (bewerken) en dan op de drie puntjes > **Ruwe configuratie-editor**.
3. Haal alles weg, plak de inhoud van `dashboard_cyd.yaml` (of `dashboard_wemos.yaml`) en klik op **Opslaan**.

Heb je beide klokken? Maak het dashboard met het ene bestand en plak in de ruwe editor het blok onder `views:` van het andere bestand eronder (vanaf `- title:`). Dan krijg je twee tabbladen.

## Heet je klok anders?

De entiteit-id's komen van de kloknaam. Heet je klok bijvoorbeeld *Keuken*, dan heet de modus `select.keuken_modus` in plaats van `select.pong_cyd_modus`.

1. Kijk het begin op: Instellingen > Apparaten en diensten > MQTT > jouw klok > klik op een entiteit > tandwiel > *Entiteit-ID*.
2. Vervang in het bestand overal `pong_cyd_` (of `pong_klok_`) door jouw begin, bijvoorbeeld `keuken_`. In Kladblok: Bewerken > Vervangen > Alles vervangen.

Staat er onder Diagnose *Klok niet gevonden*, of tonen kaarten *Entiteit niet beschikbaar*, dan klopt dit begin niet.

**Let op na de update naar v15.69 (CYD):** stond het oude CYD-apparaat (voorvoegsel `pongklok_`) nog in Home Assistant toen het nieuwe verscheen, dan kunnen de nieuwe entiteiten op `_2` eindigen (bijvoorbeeld `select.pong_cyd_modus_2`). Verwijder het oude apparaat en hernoem de entiteiten (tandwiel > Entiteit-ID), of pas het dashboard aan.

## Wat niet op het dashboard staat

De LED-kleur en de tekst boven de klok (alleen CYD) zijn nog niet via MQTT te bedienen; die stel je in op de webpagina van de klok (link onder Diagnose).

Het dashboard is geschreven aan de hand van de MQTT-aanmelding in `mqtt.ino` (v15.69), maar nog niet in een echte Home Assistant getest.
