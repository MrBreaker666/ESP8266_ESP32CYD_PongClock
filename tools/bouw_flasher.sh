#!/usr/bin/env bash
# ==========================================================================
#  bouw_flasher.sh - bouwt de firmware voor alle borden en maakt de
#  webflasher-site (die GitHub Pages toont). Wordt gebruikt door de
#  GitHub Actions-workflow (.github/workflows/firmware.yml); je hoeft dit
#  zelf niet te draaien. Voor een losse .bin: zie maak_bin.sh / maak_bin.bat.
#
#  Gebruik:  tools/bouw_flasher.sh <uitvoermap>
#  Nodig:    npm (voor ESP Web Tools), arduino-cli met esp32-core 2.0.17, esp8266-core 3.1.2,
#            TFT_eSPI (met hardware/cyd/User_Setup.h), XPT2046_Touchscreen,
#            WiFiManager, PubSubClient.
#  Omgeving: CLI="arduino-cli ..."  (optioneel, met extra opties)
#
#  Resultaat in <uitvoermap>:
#    index.html, manifest.json, versie.txt,
#    esp-web-tools/                        de webflasher
#    firmware/pongclock_cyd_vX.bin         CYD: update via WiFi (Firmware bijwerken)
#    firmware/pongclock_cyd_volledig_vX.bin CYD: alles voor USB (bootloader +
#                                          partities + boot_app0 + app, vanaf 0x0)
#    firmware/pongclock_tdeck_vX.bin       T-Deck: update via WiFi (niet onder Launcher)
#    firmware/pongclock_tdeck_volledig_vX.bin T-Deck: voor Launcher (SD-kaart) en USB vanaf 0x0
#    firmware/pongclock_wemos_vX.bin       Wemos: update via WiFi en USB (vanaf 0x0;
#                                          bij de ESP8266 zit de bootloader al in de .bin)
# ==========================================================================
set -euo pipefail

UIT="${1:?geef een uitvoermap}"
HIER="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HIER/.." && pwd)"
SKETCH="$REPO/firmware/pongclock_esp8266"
CLI="${CLI:-arduino-cli}"
WERK="$(mktemp -d)"
# T-Deck (Plus): ESP32-S3 met 16 MB flash en OPI-PSRAM
FQBN_TDECK="esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=min_spiffs,USBMode=hwcdc,CDCOnBoot=cdc"

VER="$(sed -n 's/^#define FW_NUMBER *"\([^"]*\)".*/\1/p' "$SKETCH/config.h" | head -n 1)"
[ -n "$VER" ] || { echo "FW_NUMBER niet gevonden in config.h"; exit 1; }
echo "Versie: $VER"

mkdir -p "$UIT/firmware"

# ---- ESP32-borden: CYD (ESP32) en T-Deck (ESP32-S3) ----
# esp32_bouw <naam> <chip> <fqbn>: maakt pongclock_<naam>_vX.bin (app, voor "Firmware bijwerken") en
# pongclock_<naam>_volledig_vX.bin (bootloader + partities + boot_app0 + app, voor USB vanaf 0x0).
esp32_bouw() {
  local naam="$1" chip="$2" fqbn="$3"
  # eigen bouwmap per board: anders hergebruikt arduino-cli soms de voorbewerkte sketch van het vorige board
  $CLI compile --fqbn "$fqbn" --build-path "$WERK/build_$naam" --output-dir "$WERK/$naam" "$SKETCH"
  # flash-instellingen en paden precies zoals de core ze bij een USB-upload gebruikt
  local PROPS
  PROPS="$($CLI compile --fqbn "$fqbn" --show-properties "$SKETCH")"
  prop() { printf '%s\n' "$PROPS" | sed -n "s/^$1=//p" | head -n 1; }
  local FMODE FFREQ FSIZE BLADDR PLATFORM ESPTOOL
  FMODE="$(prop build.flash_mode)"; FFREQ="$(prop build.flash_freq)"; FSIZE="$(prop build.flash_size)"
  BLADDR="$(prop build.bootloader_addr)"; PLATFORM="$(prop runtime.platform.path)"
  ESPTOOL="$(prop runtime.tools.esptool_py.path)/esptool.py"
  echo "$naam flash: $FMODE $FFREQ $FSIZE, bootloader op $BLADDR"
  cp "$WERK/$naam/pongclock_esp8266.ino.bin" "$UIT/firmware/pongclock_${naam}_$VER.bin"
  python3 "$ESPTOOL" --chip "$chip" merge_bin -o "$UIT/firmware/pongclock_${naam}_volledig_$VER.bin" \
    --flash_mode "$FMODE" --flash_freq "$FFREQ" --flash_size "$FSIZE" \
    "$BLADDR" "$WERK/$naam/pongclock_esp8266.ino.bootloader.bin" \
    0x8000    "$WERK/$naam/pongclock_esp8266.ino.partitions.bin" \
    0xe000    "$PLATFORM/tools/partitions/boot_app0.bin" \
    0x10000   "$WERK/$naam/pongclock_esp8266.ino.bin"
}

esp32_bouw cyd esp32 "esp32:esp32:esp32:PartitionScheme=min_spiffs"
# T-Deck: het volledige bestand is ook het bestand voor Launcher (SD-kaart): Launcher leest de partitietabel
# eruit en maakt dan de spiffs-partitie voor de instellingen aan.
esp32_bouw tdeck esp32s3 "$FQBN_TDECK"

# ---- Wemos D1 mini (ESP8266) ----
$CLI compile --fqbn "esp8266:esp8266:d1_mini" --build-path "$WERK/build_wemos" --output-dir "$WERK/wemos" "$SKETCH"
cp "$WERK/wemos/pongclock_esp8266.ino.bin" "$UIT/firmware/pongclock_wemos_$VER.bin"

# ---- webflasher ----
sed "s/{{VERSIE}}/$VER/g" "$REPO/flasher/index.html" > "$UIT/index.html"   # bestandsnamen met versie
# ESP Web Tools (de knop die via Web Serial flasht) komt mee op de site, niet van een CDN
EWT_VER="10.5.2"
( cd "$WERK" && npm pack --silent "esp-web-tools@$EWT_VER" >/dev/null && tar xzf "esp-web-tools-$EWT_VER.tgz" )
rm -rf "$UIT/esp-web-tools" && cp -r "$WERK/package/dist/web" "$UIT/esp-web-tools"
echo "$VER" > "$UIT/versie.txt"
cat > "$UIT/manifest.json" <<EOF
{
  "name": "Pong Klok",
  "version": "$VER",
  "new_install_prompt_erase": true,
  "builds": [
    { "chipFamily": "ESP32",
      "parts": [ { "path": "firmware/pongclock_cyd_volledig_$VER.bin", "offset": 0 } ] },
    { "chipFamily": "ESP32-S3",
      "parts": [ { "path": "firmware/pongclock_tdeck_volledig_$VER.bin", "offset": 0 } ] },
    { "chipFamily": "ESP8266",
      "parts": [ { "path": "firmware/pongclock_wemos_$VER.bin", "offset": 0 } ] }
  ]
}
EOF

rm -rf "$WERK"
ls -l "$UIT" "$UIT/firmware"
