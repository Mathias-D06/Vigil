#!/bin/bash
# Layer 2: things going wrong. A driver reset while running, a broken settings file, and nonsense values.
cd "$(dirname "$0")/.."; W="${WINE_CMD:-wine}"; mkdir -p out/t; F=$PWD/out/t/fault.json; Z="Z:$(echo $F | tr / '\\')"; L="$WINEPREFIX/drive_c/users/${USER:-$(whoami)}/AppData/Local/Vigil/vigil.log"
echo '{"gfx":1,"fps":1}' > $F; $W out/Vigil.exe --test-mode --windowed=640x360 --settings="$Z" --seconds=14 --snapshot="Z:$(echo $PWD/out/t/fault.bmp | tr / '\\')" --quit-after & sleep 5
echo '{"gfx":1,"fps":1,"gal_style":2,"app":{"test_reset":1}}' > $F; sleep 6; echo '{"density":0,"scale":0,"form":77,"theme":"red","look":"x","gfx":1,"app":{"off":5,"clicks":"no"}}' > $F; wait; echo "exit $?"; cat "$L"
echo "--- broken file"; echo '{"theme": 3, oops' > $F; timeout 40 $W out/Vigil.exe --test-mode --windowed=640x360 --settings="$Z" --seconds=2 --snapshot="Z:$(echo $PWD/out/t/fault2.bmp | tr / '\\')" --quit-after; echo "exit $?"; cat "$L"; ls out/t/fault*
