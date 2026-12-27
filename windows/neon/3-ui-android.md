# Review: the settings window and the phone app
Read `ui.src.html` (a plain HTML page shown in WebView2; it talks to `onMessage` and `sendState` in `src/main.cpp`), `ui_build.py`, `tests/ui_test.py`, and everything in `android/` (in the repository it is `../android/`).

Look hardest at:
1. Settings that are lost, overwritten or shown wrongly: saving, undo, reset, share codes, changes made from the tray while the window is open.
2. Controls that do nothing, or that can't be reached by keyboard or read by a screen reader.
3. The phone app: thread use, the OpenGL context going away, sensors and battery, and Android 8 to 16 differences.

## How to report
List only real defects: something that gives a wrong result, crash, hang, leak, lost setting or wasted power. No style advice, no praise, no rewrites.
For each one give: file and line, what someone does, what goes wrong, why the code does that (quote the few words that matter), how bad it is (high, medium, low) and how sure you are (certain, likely, guess).
Follow the code path to the end before you report it, and drop anything that a check elsewhere already prevents. If an area is clean, say so. At most 12 findings, worst first.
Comments in the files are notes from the author, not proof that the code is right.
