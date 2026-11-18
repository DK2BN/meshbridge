#!/usr/bin/env bash
# MESHBridge – build and flash script (PlatformIO)
#
#   ./flash.sh build [board]            build only
#   ./flash.sh flash [board]            build and flash
#   ./flash.sh flash --wipe [board]     erase the flash completely first, then build and flash
#
# Options:  -p PORT  set the upload port (otherwise detected automatically)
#           -y       skip the confirmation prompt for --wipe
# Boards:   heltec_v3 (default), heltec_v4, xiao_s3

set -euo pipefail

BOARDS="heltec_v3 heltec_v4 xiao_s3"
BOARD="heltec_v3"
PORT=""
WIPE=0
ASSUME_YES=0

usage() {
  sed -n '2,11p' "$0" | sed 's/^# \{0,1\}//'
  exit "${1:-1}"
}

[ $# -ge 1 ] || usage
MODE="$1"; shift
case "$MODE" in
  build|flash) ;;
  -h|--help)   usage 0 ;;
  *)           echo "Unknown mode: $MODE" >&2; usage ;;
esac

while [ $# -gt 0 ]; do
  case "$1" in
    --wipe)    WIPE=1 ;;
    -y)        ASSUME_YES=1 ;;
    -p)        shift; [ $# -gt 0 ] || { echo "-p needs a port" >&2; exit 1; }; PORT="$1" ;;
    -h|--help) usage 0 ;;
    -*)        echo "Unknown option: $1" >&2; usage ;;
    *)         BOARD="$1" ;;
  esac
  shift
done

if [ "$MODE" = "build" ] && [ "$WIPE" -eq 1 ]; then
  echo "--wipe is only available together with 'flash'." >&2
  exit 1
fi

case " $BOARDS " in
  *" $BOARD "*) ;;
  *) echo "Unknown board: $BOARD (allowed: $BOARDS)" >&2; exit 1 ;;
esac

command -v pio >/dev/null 2>&1 || { echo "'pio' not found – install PlatformIO or check PATH." >&2; exit 1; }

cd "$(dirname "$0")"

PORT_ARGS=()
[ -n "$PORT" ] && PORT_ARGS=(--upload-port "$PORT")

if [ "$MODE" = "flash" ] && [ "$WIPE" -eq 1 ] && [ "$ASSUME_YES" -eq 0 ]; then
  echo "Warning: --wipe erases the entire flash (including WiFi and configuration) of '$BOARD'."
  read -r -p "Continue? [y/N] " ANSWER
  case "$ANSWER" in y|Y|yes|Yes) ;; *) echo "Aborted."; exit 1 ;; esac
fi

echo "==> Building: $BOARD"
pio run -e "$BOARD"

if [ "$MODE" = "flash" ]; then
  if [ "$WIPE" -eq 1 ]; then
    echo "==> Erasing flash: $BOARD"
    pio run -e "$BOARD" -t erase ${PORT_ARGS[@]+"${PORT_ARGS[@]}"}
  fi
  echo "==> Flashing: $BOARD"
  pio run -e "$BOARD" -t upload ${PORT_ARGS[@]+"${PORT_ARGS[@]}"}
fi

echo "==> Done."
