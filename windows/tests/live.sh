#!/bin/bash
# Layer 2: the real exe under Wine. Real mouse clicks, frame limits, and settings changed while it runs.
cd "$(dirname "$0")/.."; W="${WINE_CMD:-wine}"; mkdir -p out/t; F=$PWD/out/t/live.json; Z="Z:$(echo $F | tr / '\\')"; L="$WINEPREFIX/drive_c/users/${USER:-$(whoami)}/AppData/Local/Vigil/vigil.log"
echo '{"gfx":1,"fps":0}' > $F; $W out/Vigil.exe --test-mode --windowed=800x450 --settings="$Z" & sleep 5
WID=$(xdotool search --name "Vigil test" | head -1); echo "window $WID"; xdotool mousemove 200 150; sleep .5
for i in 1 2 3; do xdotool mousemove $((200+i*20)) 150 click 1; sleep 1.2; done; echo "--- 60 fps limit"; echo '{"gfx":1,"fps":1}' > $F; sleep 3.5
echo "--- quality Medium, galaxy style 3"; echo '{"gfx":2,"fps":1,"gal_style":3}' > $F; sleep 3
echo "--- three quick clicks"; xdotool click --repeat 3 --delay 150 1; sleep 2.5; echo '{"gfx":1,"fps":0}' > $F; sleep 1; echo "--- left alone for 22 s"; sleep 22
touch out/t/stop; echo '--- quit'; xdotool key --window $WID alt+F4; sleep 3; cat "$L"; kill %1 2>/dev/null; ${WINE_CMD:-wine} wineboot -k >/dev/null 2>&1; exit 0
