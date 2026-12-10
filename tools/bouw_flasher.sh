#!/usr/bin/env bash
# ==========================================================================
#  bouw_flasher.sh - bouwt de firmware voor beide borden en maakt de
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

VER="$(sed -n 's/^#define FW_NUMBER *"\([^"]*\)".*/\1/p' "$SKETCH/config.h" | head -n 1)"
[ -n "$VER" ] || { echo "FW_NUMBER niet gevonden in config.h"; exit 1; }
echo "Versie: $VER"

mkdir -p "$UIT/firmware"

# ---- CYD (ESP32) ----
FQBN_CYD="esp32:esp32:esp32:PartitionScheme=min_spiffs"
$CLI compile --fqbn "$FQBN_CYD" --output-dir "$WERK/cyd" "$SKETCH"
# flash-instellingen en paden precies zoals de core ze bij een USB-upload gebruikt
PROPS="$($CLI compile --fqbn "$FQBN_CYD" --show-properties "$SKETCH")"
prop() { printf '%s\n' "$PROPS" | sed -n "s/^$1=//p" | head -n 1; }
FMODE="$(prop build.flash_mode)"; FFREQ="$(prop build.flash_freq)"; FSIZE="$(prop build.flash_size)"
BLADDR="$(prop build.bootloader_addr)"; PLATFORM="$(prop runtime.platform.path)"
ESPTOOL="$(prop runtime.tools.esptool_py.path)/esptool.py"
echo "CYD flash: $FMODE $FFREQ $FSIZE, bootloader op $BLADDR"
cp "$WERK/cyd/pongclock_esp8266.ino.bin" "$UIT/firmware/pongclock_cyd_$VER.bin"
python3 "$ESPTOOL" --chip esp32 merge_bin -o "$UIT/firmware/pongclock_cyd_volledig_$VER.bin" \
  --flash_mode "$FMODE" --flash_freq "$FFREQ" --flash_size "$FSIZE" \
  "$BLADDR" "$WERK/cyd/pongclock_esp8266.ino.bootloader.bin" \
  0x8000    "$WERK/cyd/pongclock_esp8266.ino.partitions.bin" \
  0xe000    "$PLATFORM/tools/partitions/boot_app0.bin" \
  0x10000   "$WERK/cyd/pongclock_esp8266.ino.bin"

# ---- Wemos D1 mini (ESP8266) ----
$CLI compile --fqbn "esp8266:esp8266:d1_mini" --output-dir "$WERK/wemos" "$SKETCH"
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
    { "chipFamily": "ESP8266",
      "parts": [ { "path": "firmware/pongclock_wemos_$VER.bin", "offset": 0 } ] }
  ]
}
EOF

rm -rf "$WERK"
ls -l "$UIT" "$UIT/firmware"
