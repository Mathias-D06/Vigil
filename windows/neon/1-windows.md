# Review: the Windows app
Vigil is a live wallpaper: an eye drawn in text characters behind the desktop icons. Read all of `src/` (C++17, Win32, OpenGL 3.3, WebView2) and `README.md`.

Three threads share `sh` in `main.cpp`: the tray and settings window, the wallpaper windows inside Explorer, and drawing.

Look hardest at:
1. Races, deadlocks (`SendMessageW` between threads) and use of a window or context after it has gone.
2. Explorer restarting, displays added or removed, sleep, lock, driver reset (`drawUntil` returning true).
3. Pacing with several displays at different refresh rates, vsync, and automatic quality going up and down.
4. The WebView2 calls: vtable slots in `wv2_slots.hpp`, reference counts, and closing the window while it is still opening.
5. Settings: a damaged file, a failed save, odd types, "Start with Windows".
6. Clicks: `WM_INPUT` and `WM_TAP`, including icons, drags, and swapped mouse buttons.

## How to report
List only real defects: something that gives a wrong result, crash, hang, leak, lost setting or wasted power. No style advice, no praise, no rewrites.
For each one give: file and line, what someone does, what goes wrong, why the code does that (quote the few words that matter), how bad it is (high, medium, low) and how sure you are (certain, likely, guess).
Follow the code path to the end before you report it, and drop anything that a check elsewhere already prevents. If an area is clean, say so. At most 12 findings, worst first.
Comments in the files are notes from the author, not proof that the code is right.
