#!/bin/bash
# Builds Vigil.exe. Needs mingw-w64 and nlohmann-json (Ubuntu: apt install mingw-w64 nlohmann-json3-dev)
set -e; cd "$(dirname "$0")"; mkdir -p out inc/nlohmann; cp -r /usr/include/nlohmann/* inc/nlohmann/
x86_64-w64-mingw32-windres app.rc -O coff -o out/app.res
x86_64-w64-mingw32-g++-posix -std=c++17 -O2 -municode -mwindows -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DVIGIL_VERSION='"1.4.0"' -Iinc -Wall -Wno-misleading-indentation -Wno-cast-function-type \
  src/main.cpp out/app.res -o out/Vigil.exe -static -s -lopengl32 -lgdi32 -ldwmapi -lole32 -lshell32 -luuid -lwtsapi32 -lwinmm -ladvapi32 -luser32 -lwinhttp -lbcrypt -lversion
ls -la out/Vigil.exe
