#!/usr/bin/env bash
# ==========================================================================
#  maak_bin.sh - maakt van de GitHub-zip een .bin voor "Firmware bijwerken"
#  (Linux-versie van maak_bin.bat)
#
#  Gebruik:  ./maak_bin.sh                 nieuwste *PongClock*.zip in ~/Downloads
#            ./maak_bin.sh pad/naar/zip    deze zip
#            ./maak_bin.sh zip 1|2|3|4     zonder vraag: 1 = CYD, 2 = Wemos, 3 = CYD en Wemos, 4 = T-Deck
#  Nodig:    Arduino IDE 2 (AppImage of zip) of een losse arduino-cli. Ontbreken de
#            esp32-core 2.0.17, de esp8266-core, de bibliotheken of User_Setup.h,
#            dan biedt het script aan die te installeren.
#  Resultaat: pongclock_cyd_vX.bin / pongclock_wemos_vX.bin naast de zip. Voor de T-Deck ook
#            pongclock_tdeck_volledig_vX.bin: voor Launcher (SD-kaart) en voor USB vanaf 0x0.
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

if [ -f "$PADFILE" ]; then
  case "$(head -n 1 "$PADFILE")" in /tmp/.mount_*) ;; *) probeer "$(head -n 1 "$PADFILE")" ;; esac
fi
probeer "$(command -v arduino-cli 2>/dev/null)"
probeer "$HOME/.local/bin/arduino-cli"
probeer "$HOME/bin/arduino-cli"
# een draaiende AppImage van de IDE is gekoppeld onder /tmp/.mount_*. Die map verdwijnt als de IDE
# dicht gaat, dus kopieer arduino-cli (een los programma) naar ~/.cache/pongclock.
if [ -z "$CLI" ]; then
  for m in /tmp/.mount_*; do
    if [ -x "$m/resources/app/lib/backend/resources/arduino-cli" ]; then
      mkdir -p "$HOME/.cache/pongclock" \
        && cp -f "$m/resources/app/lib/backend/resources/arduino-cli" "$HOME/.cache/pongclock/arduino-cli" \
        && probeer "$HOME/.cache/pongclock/arduino-cli"
      break
    fi
  done
fi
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
  ZIP="$(ls -t "$HOME"/Downloads/*PongClock*.zip 2>/dev/null | head -n 1)"
fi
[ -n "$ZIP" ] && [ -f "$ZIP" ] || fout "geen zip gevonden. Geef de zip van GitHub mee: ./maak_bin.sh ~/Downloads/ESP8266_ESP32CYD_PongClock-main.zip"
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
  echo " 3 = CYD en Wemos"
  echo " 4 = LilyGO T-Deck (ESP32-S3)"
  while :; do
    read -r -n 1 -p "Kies 1, 2, 3 of 4: " KEUZE; echo
    case "$KEUZE" in 1|2|3|4) break ;; esac
  done
fi

# ---- 5. ontbreken er borden, bibliotheken of User_Setup.h? Dan na een vraag installeren ----
URL_ESP32="https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json"
URL_ESP8266="https://arduino.esp8266.com/stable/package_esp8266com_index.json"
URLS="$URL_ESP32,$URL_ESP8266"
ESP32_VER="2.0.17"            # vast: 3.x werkt niet met deze firmware
ESP8266_VER="3.1.2"

vraag() {   # $1 = vraag; Enter = ja
  local a
  read -r -p "$1 [J/n] " a
  case "$a" in n|N|nee|Nee) return 1 ;; *) return 0 ;; esac
}
cli() { "$CLI" "${CFG[@]}" "$@" >> "$LOG" 2>&1; }
core_versie() { "$CLI" "${CFG[@]}" core list 2>/dev/null | awk -v id="$1" '$1==id {print $2}'; }
lib_versie() { "$CLI" "${CFG[@]}" lib list 2>/dev/null | awk -v n="$1" '$1==n {print $2}'; }

NODIG_CORE=()     # "id@versie"
NODIG_LIB=()      # "naam@versie"
VOOR_CYD=0; VOOR_WEMOS=0
case "$KEUZE" in 1|4) VOOR_CYD=1 ;; 2) VOOR_WEMOS=1 ;; 3) VOOR_CYD=1; VOOR_WEMOS=1 ;; esac   # T-Deck = zelfde core en scherm-bibliotheek als de CYD

if [ "$VOOR_CYD" = 1 ]; then
  v="$(core_versie esp32:esp32)"
  if [ "$v" != "$ESP32_VER" ]; then
    [ -n "$v" ] && log "esp32-core $v staat erop, maar deze firmware heeft $ESP32_VER nodig."
    NODIG_CORE+=("esp32:esp32@$ESP32_VER")
  fi
  for l in TFT_eSPI@2.5.43 XPT2046_Touchscreen@1.4; do
    [ -n "$(lib_versie "${l%@*}")" ] || NODIG_LIB+=("$l")
  done
fi
if [ "$VOOR_WEMOS" = 1 ] && [ -z "$(core_versie esp8266:esp8266)" ]; then
  NODIG_CORE+=("esp8266:esp8266@$ESP8266_VER")
fi
for l in WiFiManager@2.0.17 PubSubClient@2.8; do
  [ -n "$(lib_versie "${l%@*}")" ] || NODIG_LIB+=("$l")
done

if [ ${#NODIG_CORE[@]} -gt 0 ] || [ ${#NODIG_LIB[@]} -gt 0 ]; then
  echo
  echo "Dit ontbreekt nog om te kunnen bouwen:"
  for c in "${NODIG_CORE[@]}"; do echo "  bord:        $c"; done
  for l in "${NODIG_LIB[@]}"; do echo "  bibliotheek: $l"; done
  echo "Het downloaden van een bord kan een paar honderd MB zijn en een paar minuten duren."
  if vraag "Nu installeren?"; then
    echo "Bordenlijst bijwerken..."
    cli core update-index --additional-urls "$URLS" || fout "bordenlijst bijwerken mislukt (internet?)"
    for c in "${NODIG_CORE[@]}"; do
      echo "Installeren: $c"
      cli core install "$c" --additional-urls "$URLS" || fout "installeren van $c mislukt"
    done
    [ ${#NODIG_LIB[@]} -gt 0 ] && { cli lib update-index || fout "bibliotheekenlijst bijwerken mislukt (internet?)"; }
    for l in "${NODIG_LIB[@]}"; do
      echo "Installeren: $l"
      cli lib install "$l" || fout "installeren van bibliotheek $l mislukt"
    done
    log "Installeren klaar."
  else
    log "Niet geinstalleerd; bouwen gaat waarschijnlijk mis."
  fi
fi

# esptool van de esp32-core 2.0.17 draait op Linux met python3 en heeft pyserial nodig
if [ "$VOOR_CYD" = 1 ]; then
  if ! command -v python3 >/dev/null 2>&1; then
    echo
    echo "python3 ontbreekt; de esp32-core heeft het nodig."
    if command -v apt-get >/dev/null 2>&1 && vraag "Nu installeren met: sudo apt install python3 python3-serial ?"; then
      sudo apt-get install -y python3 python3-serial || log "installeren van python3 mislukt"
    fi
  elif ! python3 -c 'import serial' >/dev/null 2>&1; then
    echo
    echo "De Python-module 'serial' (pyserial) ontbreekt; esptool heeft die nodig om de .bin te maken."
    if command -v apt-get >/dev/null 2>&1; then
      if vraag "Nu installeren met: sudo apt install python3-serial ? (vraagt om je wachtwoord)"; then
        sudo apt-get install -y python3-serial >> "$LOG" 2>&1 && log "python3-serial geinstalleerd." \
          || log "installeren van python3-serial mislukt"
      fi
    else
      echo "Installeer het zelf, bijvoorbeeld: pip3 install --user pyserial"
    fi
    python3 -c 'import serial' >/dev/null 2>&1 || log "Let op: pyserial ontbreekt nog; bouwen voor de CYD gaat dan mis."
  fi
fi

# User_Setup.h voor de CYD in de TFT_eSPI-bibliotheek
if [ "$VOOR_CYD" = 1 ]; then
  SKETCHBOOK="$("$CLI" "${CFG[@]}" config get directories.user 2>/dev/null | tail -n 1)"
  [ -n "${ARDUINO_DIRECTORIES_USER:-}" ] && SKETCHBOOK="$ARDUINO_DIRECTORIES_USER"
  [ -d "$SKETCHBOOK" ] || SKETCHBOOK="$HOME/Arduino"
  TFTDIR="$SKETCHBOOK/libraries/TFT_eSPI"
  BRON="$SKETCH/../../hardware/cyd/User_Setup.h"
  if [ -d "$TFTDIR" ] && [ -f "$BRON" ] && ! cmp -s "$BRON" "$TFTDIR/User_Setup.h"; then
    echo
    echo "De scherminstellingen voor de CYD en T-Deck (User_Setup.h) staan nog niet in $TFTDIR."
    if vraag "Nu kopieren? (het oude bestand wordt bewaard als User_Setup.h.orig)"; then
      [ -f "$TFTDIR/User_Setup.h" ] && [ ! -f "$TFTDIR/User_Setup.h.orig" ] && cp "$TFTDIR/User_Setup.h" "$TFTDIR/User_Setup.h.orig"
      cp -f "$BRON" "$TFTDIR/User_Setup.h" && log "User_Setup.h gekopieerd naar $TFTDIR"
    else
      log "User_Setup.h niet gekopieerd; het scherm blijft dan wit of zwart."
    fi
  fi
fi

OK=0
bouw() {   # $1 = naam, $2 = FQBN, $3 = chip (alleen als er ook een volledig bestand moet komen)
  local out="$WERK/out_$1"
  echo
  echo "=== $1 bouwen, dit duurt een paar minuten ==="
  echo "=== $1 $2 ===" >> "$LOG"
  if "$CLI" "${CFG[@]}" compile --fqbn "$2" --output-dir "$out" "$SKETCH" >> "$LOG" 2>&1 \
     && [ -f "$out/pongclock_esp8266.ino.bin" ]; then
    cp -f "$out/pongclock_esp8266.ino.bin" "$UIT/pongclock_$1_$VER.bin"
    log "Gemaakt: $UIT/pongclock_$1_$VER.bin"
    OK=1
    [ -n "${3:-}" ] && volledig "$1" "$2" "$3" "$out"
  else
    echo "FOUT bij het bouwen voor $1. De laatste regels uit het verslag:"
    tail -n 25 "$LOG"
  fi
}

# volledig <naam> <fqbn> <chip> <map>: bootloader + partities + boot_app0 + programma in een bestand (vanaf 0x0).
# Voor de T-Deck: dat bestand heeft Launcher nodig om de spiffs-partitie voor de instellingen aan te maken.
volledig() {
  local props prop_ esptool fmode ffreq fsize bladdr platform
  props="$("$CLI" "${CFG[@]}" compile --fqbn "$2" --show-properties "$SKETCH" 2>>"$LOG")"
  prop_() { printf '%s\n' "$props" | sed -n "s/^$1=//p" | head -n 1; }
  esptool="$(prop_ runtime.tools.esptool_py.path)/esptool.py"
  fmode="$(prop_ build.flash_mode)"; ffreq="$(prop_ build.flash_freq)"; fsize="$(prop_ build.flash_size)"
  bladdr="$(prop_ build.bootloader_addr)"; platform="$(prop_ runtime.platform.path)"
  if python3 "$esptool" --chip "$3" merge_bin -o "$UIT/pongclock_$1_volledig_$VER.bin" \
       --flash_mode "$fmode" --flash_freq "$ffreq" --flash_size "$fsize" \
       "$bladdr" "$4/pongclock_esp8266.ino.bootloader.bin" \
       0x8000 "$4/pongclock_esp8266.ino.partitions.bin" \
       0xe000 "$platform/tools/partitions/boot_app0.bin" \
       0x10000 "$4/pongclock_esp8266.ino.bin" >> "$LOG" 2>&1; then
    log "Gemaakt: $UIT/pongclock_$1_volledig_$VER.bin (voor Launcher op de SD-kaart, of USB vanaf 0x0)"
  else
    log "FOUT: volledig bestand voor $1 maken mislukt (zie verslag)"
  fi
}

FQBN_TDECK="esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=min_spiffs,USBMode=hwcdc,CDCOnBoot=cdc"

case "$KEUZE" in
  4) bouw tdeck "$FQBN_TDECK" esp32s3 ;;
  1) bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs" ;;
  2) bouw wemos "esp8266:esp8266:d1_mini" ;;
  3) bouw cyd "esp32:esp32:esp32:PartitionScheme=min_spiffs"
     bouw wemos "esp8266:esp8266:d1_mini" ;;
  *) fout "ongeldige keuze '$KEUZE' (1, 2, 3 of 4)" ;;
esac

echo
if [ "$OK" = 1 ]; then
  echo "Klaar. Upload de .bin in de webinterface: Systeem - Firmware bijwerken."
  [ "$KEUZE" = 4 ] && echo "T-Deck met Launcher: zet het bestand met 'volledig' in de naam op de SD-kaart en installeer het met Launcher."
else
  echo "Er is geen .bin gemaakt, zie de meldingen hierboven."
fi
echo "Het verslag staat in: $LOG"
[ "$OK" = 1 ]
