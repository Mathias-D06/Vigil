#!/bin/bash
# usage: run.sh name seconds WxH 'json settings' [extra args]  -> out/name.png and the log. Runs the real exe under Wine.
cd "$(dirname "$0")/.."; W="${WINE_CMD:-wine}"; mkdir -p out/t; echo "$4" > out/t/$1.json; Z() { echo "Z:$PWD/$1" | tr / '\\'; }
timeout 120 $W out/Vigil.exe --test-mode --windowed=$3 --seconds=$2 --snapshot="$(Z out/t/$1.bmp)" --quit-after --settings="$(Z out/t/$1.json)" ${@:5}; echo "exit $?"
cat "$WINEPREFIX/drive_c/users/${USER:-$(whoami)}/AppData/Local/Vigil/vigil.log"; [ -f out/t/$1.bmp ] && convert out/t/$1.bmp out/$1.png
