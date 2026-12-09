#!/usr/bin/env bash
# ==========================================================================
#  maak_bin.sh - maakt van de GitHub-zip een .bin voor "Firmware bijwerken"
#  (Linux-versie van maak_bin.bat)
#
#  Gebruik:  ./maak_bin.sh                 nieuwste ESP8266_PongClock*.zip in ~/Downloads
#            ./maak_bin.sh pad/naar/zip    deze zip
#            ./maak_bin.sh zip 1|2|3       zonder vraag: 1 = CYD, 2 = Wemos, 3 = allebei
#  Nodig:    Arduino IDE 2 (AppImage of zip) of een losse arduino-cli, met de
#            esp32-core 2.0.17 en/of de esp8266-core, en de bibliotheken.
#  Resultaat: pongclock_cyd_vX.bin / pongclock_wemos_vX.bin naast de zip.
#  Verslag:  maak_bin_log.txt naast dit script.
# ==========================================================================

set -u

HIER="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
LOG="$HIER/maak_bin_log.txt"
PADFILE="$HIER/maak_bin_pad.txt"
ZIP="${1:-}"
KEUZE="${2:-}"
CLI=""

echo "maak_bin.sh gestart $(date)" > "$LOG"
log() { echo "$*" | tee -a "$LOG"; }
fout() { echo; log "FOUT: $*"; echo "Het verslag staat in: $LOG"; exit 1; }

# ---- 1. arduino-cli zoeken ----
probeer() { [ -z "$CLI" ] && [ -n "${1:-}" ] && [ -f "$1" ] && [ -x "$1" ] && CLI="$1"; return 0; }

# arduino-cli uit een AppImage van de IDE halen (eenmalig, naar ~/.cache/pongclock)
uit_appimage() {
  local img="$1" doel="$HOME/.cache/pongclock/ide_cli"
  [ -n "$CLI" ] && return 0
  [ -f "$img" ] || return 0
  echo "arduino-cli uit $(basename "$img") halen..."
  chmod +x "$img" 2>/dev/null
  rm -rf "$doel" && mkdir -p "$doel" || return 0
  ( cd "$doel" && "$img" --appimage-extract 'resources/app/lib/backend/resources/arduino-cli' >/dev/null 2>&1 )
  probeer "$doel/squashfs-root/resources/app/lib/backend/resources/arduino-cli"
}

zoekin() {
  [ -n "$CLI" ] && return 0
  [ -d "$1" ] || return 0
  local f
  f="$(find "$1" -maxdepth 8 -type f -name arduino-cli -perm -u+x 2>/dev/null | head -n 1)"
  probeer "$f"
  if [ -z "$CLI" ]; then
    f="$(find "$1" -maxdepth 3 -type f -iname 'arduino-ide*.AppImage' 2>/dev/null | sort | tail -n 1)"
    [ -n "$f" ] && uit_appimage "$f"
  fi
  return 0
}

[ -f "$PADFILE" ] && probeer "$(head -n 1 "$PADFILE")"
probeer "$(command -v arduino-cli 2>/dev/null)"
probeer "$HOME/.local/bin/arduino-cli"
probeer "$HOME/bin/arduino-cli"
# een draaiende AppImage van de IDE is gekoppeld onder /tmp/.mount_*
for m in /tmp/.mount_*; do probeer "$m/resources/app/lib/backend/resources/arduino-cli"; done
if [ -z "$CLI" ]; then
  echo "arduino-cli zoeken, even geduld..."
  for d in "$HIER" "$HOME/Applications" "$HOME/Programs" "$HOME/Downloads" "$HOME/Bureaublad" "$HOME/Desktop" \
           "$HOME/Documenten" "$HOME/Documents" "$HOME/arduino" /opt; do
    zoekin "$d"
  done
fi
if [ -z "$CLI" ]; then
  echo
  echo "arduino-cli niet gevonden."
  echo "Geef de map van je Arduino IDE, of het pad van de AppImage of van arduino-cli zelf."
  read -r -p "Pad: " IDEDIR
  IDEDIR="${IDEDIR%\"}"; IDEDIR="${IDEDIR#\"}"; IDEDIR="${IDEDIR%\'}"; IDEDIR="${IDEDIR#\'}"
  IDEDIR="${IDEDIR/#\~/$HOME}"
  if [ -f "$IDEDIR" ]; then
    case "$IDEDIR" in
      *.AppImage|*.appimage) uit_appimage "$IDEDIR" ;;
      *) probeer "$IDEDIR" ;;
    esac
  else
    probeer "$IDEDIR/resources/app/lib/backend/resources/arduino-cli"
    probeer "$IDEDIR/arduino-cli"
    zoekin "$IDEDIR"
  fi
fi
[ -n "$CLI" ] || fout "arduino-cli niet gevonden"
echo "$CLI" > "$PADFILE"
log "Arduino CLI: $CLI"

# ---- waar staan de borden en bibliotheken? ----
# IDE 2 op Linux: ~/.arduino15 en ~/Arduino, instellingen in ~/.arduinoIDE/arduino-cli.yaml.
# Een map "portable" naast de IDE gaat voor.
CFG=()
[ -f "$HOME/.arduinoIDE/arduino-cli.yaml" ] && CFG=(--config-file "$HOME/.arduinoIDE/arduino-cli.yaml")
CLIDIR="$(dirname "$CLI")"
IDEROOT="$(cd "$CLIDIR/../../../../.." 2>/dev/null && pwd)"
PORT=""
[ -n "$IDEROOT" ] && [ -d "$IDEROOT/portable" ] && PORT="$IDEROOT/portable"
[ -z "$PORT" ] && [ -d "$CLIDIR/portable" ] && PORT="$CLIDIR/portable"
if [ -n "$PORT" ]; then
  log "Portable map: $PORT"
  CFG=()
  export ARDUINO_DIRECTORIES_DATA="$PORT"
  export ARDUINO_DIRECTORIES_DOWNLOADS="$PORT/staging"
  export ARDUINO_DIRECTORIES_USER="$PORT"
  [ -d "$PORT/sketchbook" ] && export ARDUINO_DIRECTORIES_USER="$PORT/sketchbook"
fi

echo
echo "Geinstalleerde borden:"
"$CLI" "${CFG[@]}" core list 2>&1 | tee -a "$LOG"

# ---- 2. welke zip? ----
if [ -z "$ZIP" ]; then
  ZIP="$(ls -t "$HOME"/Downloads/ESP8266_PongClock*.zip 2>/dev/null | head -n 1)"
fi
[ -n "$ZIP" ] && [ -f "$ZIP" ] || fout "geen zip gevonden. Geef de zip van GitHub mee: ./maak_bin.sh ~/Downloads/ESP8266_PongClock-cyd.zip"
ZIP="$(readlink -f "$ZIP")"
UIT="$(dirname "$ZIP")"
echo
log "Zip: $ZIP"

# ---- 3. uitpakken ----
WERK="${TMPDIR:-/tmp}/pongclock_build_$(id -u)"
rm -rf "$WERK" && mkdir -p "$WERK" || fout "kan $WERK niet maken"
echo "Uitpakken..."
if command -v unzip >/dev/null 2>&1; then
  unzip -q "$ZIP" -d "$WERK" >> "$LOG" 2>&1
else
  python3 -m zipfile -e "$ZIP" "$WERK" >> "$LOG" 2>&1
fi
SKETCH="$(find "$WERK" -maxdepth 4 -path '*/firmware/pongclock_esp8266/pongclock_esp8266.ino' -print -quit)"
[ -n "$SKETCH" ] || fout "uitpakken mislukt, of geen firmware/pongclock_esp8266 in de zip"
SKETCH="$(dirname "$SKETCH")"

VER="$(sed -n 's/^#define FW_NUMBER *"\([^"]*\)".*/\1/p' "$SKETCH/config.h" | head -n 1)"
[ -n "$VER" ] || VER="onbekend"
log "Versie: $VER"

# ---- 4. welk board? ----
if [ -z "$KEUZE" ]; then
  echo
  echo " 1 = CYD (ESP32-2432S028R)"
  echo " 2 = Wemos D1 mini (ESP8266)"
  echo " 3 = allebei"
  while :; do
    read -r -n 1 -p "Kies 1, 2 of 3: " KEUZE; echo
    case "$KEUZE" in 1|2|3) break ;; esac
  done
fi

OK=0
bouw() {   # $1 = naam, $2 = FQBN
  local out="$WERK/out_$1"
  echo
  echo "=== $1 bouwen, dit duurt een paar minuten ==="
  echo "=== $1 $2 ===" >> "$LOG"
  if "$CLI" "${CFG[@]}" compile --fqbn "$2" --output-dir "$out" "$SKETCH" >> "$LOG" 2>&1 \
     && [ -f "$out/pongclock_esp8266.ino.bin" ]; then
    cp -f "$out/pongclock_esp8266.ino.bin" "$UIT/pongclock_$1_$VER.bin"
    log "Gemaakt: $UIT/pongclock_$1_$VER.bin"
    OK=1
  else
    echo "FOUT bij het bouwen voor $1. De laatste regels uit het verslag:"
    tail -n 25 "$LOG"
  fi
}

case "$KEUZE" in
  1) bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs" ;;
  2) bouw wemos "esp8266:esp8266:d1_mini" ;;
  3) bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs"
     bouw wemos "esp8266:esp8266:d1_mini" ;;
  *) fout "ongeldige keuze '$KEUZE' (1, 2 of 3)" ;;
esac

echo
if [ "$OK" = 1 ]; then
  echo "Klaar. Upload de .bin in de webinterface: Systeem - Firmware bijwerken."
else
  echo "Er is geen .bin gemaakt, zie de meldingen hierboven."
fi
echo "Het verslag staat in: $LOG"
[ "$OK" = 1 ]
