#!/bin/bash
# Layer 2: attaching behind the icons, pausing when covered, waking again. Usage: desktop.sh classic|raised
cd "$(dirname "$0")/.."; W="${WINE_CMD:-wine}"; F=$PWD/out/t/desk.json; Z="Z:$(echo $F | tr / '\\')"; echo '{"gfx":1,"fps":1,"look":3}' > $F
timeout 45 $W out/fake_explorer.exe $1 & sleep 3; timeout 40 $W out/Vigil.exe --test-mode --background --settings="$Z" & sleep 6
xdotool mousemove 700 500 click 1; sleep 1.5; import -window root out/desk_$1.png; xdotool mousemove 50 32 click 1; sleep 1.5; sleep 15
cat "$WINEPREFIX/drive_c/users/${USER:-$(whoami)}/AppData/Local/Vigil/vigil.log"
