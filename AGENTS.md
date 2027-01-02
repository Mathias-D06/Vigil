# Vigil

An eye drawn in text characters, as a live wallpaper for Windows, Android, Lively and Wallpaper Engine, and as a web page. `README.md` says what it does; this file says how to change it safely. If there is a `HANDOFF.md`, read it first: it holds the current state of the work.

## Where things are

| Part | Edit this | Built from it, never edit by hand |
|---|---|---|
| Drawing engine and wallpaper | `wallpaper/index.html` | `*.glsl` and `tables.json` in `windows/assets/` and `android/assets/` |
| Settings list | `schema.json` | `wallpaper/LivelyProperties.json`, `wallpaper/project.json` |
| Web page and the phone's settings page | `web/panel.html`, with the pictures in `windows/assets/thumbs.json` | `web/index.html`, `android/assets/index.html` |
| Windows settings window | `windows/ui.src.html` | `windows/assets/ui.html` |
| Windows app | `windows/src/` | `windows/out/Vigil.exe` |
| Android app | `android/src/` | `android/out/Vigil.apk` |

The eye's behaviour is written three times: in `wallpaper/index.html` (JavaScript), `windows/src/eye.hpp` (C++) and `android/src/app/vigil/eye/Eye.java`. Change all three together. The shaders are shared, so a new uniform also has to be set in `windows/src/painter.hpp` and `Painter.java`.

The scene shader is too big to build in one go in a Windows browser (over 20 seconds, with the page blank). The page and the Android app build it for one mix at a time with `#define BG`, `COMP`, `CFX` and `EYE`, so use those names in the shader and not `uBgStyle`, `uCompanion`, `uCursorFx` and `uEye`.

Displays that touch and show the same world are linked by `windows/src/link.hpp`: one of them has the creature and the others draw it through `uLink`. The shader code for that is inside `#if LINK`, which only the Windows app turns on, so a single display, phones and the web page draw exactly what they did without it. Keep it that way.

## After a change

| Changed | Run, in this order |
|---|---|
| `wallpaper/index.html` or `schema.json` | `python3 build.py`, `python3 windows/export.py`, `python3 windows/ui_build.py`, `bash windows/build.sh`, `bash android/build.sh` |
| `web/panel.html` | `python3 build.py`, `bash android/build.sh` |
| `windows/ui.src.html` | `python3 windows/ui_build.py`, `bash windows/build.sh` |
| `windows/src/` | `bash windows/build.sh` |
| `android/` | `bash android/build.sh` |

The two `build.sh` scripts need Linux or WSL. What to install is in `windows/README.md` and `android/README.md`.

## Tests

- Engine, web page and settings: `python3 tests/test_fixes.py`, `tests/test_wallpaper.py`, `tests/test_graphics.py`. Presets, reset and undo there: `tests/test_presets.py`
- Windows settings window: `python3 windows/tests/ui_test.py`. Looks for each display and presets: `windows/tests/displays_test.py`
- Several displays without having them: `Vigil.exe --test-mode --windowed=560x340 --screens=2` opens one window for each. Run `Vigil.exe --test-mode` again for its settings window
- Behind the real desktop icons, on every display: `powershell -ExecutionPolicy Bypass -File windows/tests/desktop_test.ps1`, with Vigil closed. The tests in ordinary windows cannot show a wallpaper that Windows hides, so run this after any change to `desktop.hpp` or to how the windows are made
- Eye behaviour: `windows/tests/eye_test.cpp`, with the command on its first line
- Linked displays: `windows/tests/link_test.cpp`, with the command on its first line. Two windows from `--screens=2` are linked when they show the same world
- The updater: `windows/tests/update_test.cpp`, and the real exe on Windows against a pretend release: `python windows/tests/update_test.py <Vigil.exe> <a build that says 9.9.9>`. Outside `--test-mode` the exe only ever asks GitHub
- Opening a new Vigil over an older one that is running, with the real older releases and your own Vigil closed: `python windows/tests/over_test.py <Vigil.exe> <older Vigil-Windows.zip>...`. It relies on the window class `VigilMain` and on `WM_CLOSE` ending Vigil, so keep both
- Android behaviour and drawing, without a phone: `bash android/tests/run.sh`
- The real exe under Wine: `windows/tests/*.sh`
- The real exe on Windows: `powershell -ExecutionPolicy Bypass -File windows/neon/neon.ps1 -SkipReview -Vigil <path to Vigil.exe>` opens 16 small windows and saves a picture and log of each
- Clicking through the app: `windows/tests/ui-scenarios.md`, including what never to press

The Python tests draw in software, so they can't show a slow shader build. After changing the scene shader, open the settings window in the real exe with an empty browser cache.

Read the output of the Python tests, not only the exit code: some print results for you to judge.

## Rules

- Test with `Vigil.exe --test-mode --settings=<a temporary file>`, so the person's own settings and startup entry are left alone.
- `displays` in the settings file holds a look for each monitor id, complete rather than only the differences. Quality, frame rate and `app` are shared (`shared()` in `settings.hpp`, `PERF` in the settings window), so keep the two in step.
- Hold every number from a file or a share code to its range (`LIM` in the engine, `lim` in `tables.json`).
- A wallpaper window on the desktop must never be exactly the size of its display. The graphics driver then treats it as a fullscreen game when the desktop is clicked, and hides the icons and the taskbar.
- Clocks and animation phases are doubles. As floats they stop after about 36 hours of running.
- The app must cost nothing while hidden: covered, locked, display off or paused.
- A release on GitHub needs `Vigil.exe` itself as a file, beside the zip, and `Vigil.apk`: the updaters look for those names. The release must not be a draft or a pre-release, and the tag must be `v` and three numbers.
- `android/vigil.keystore` is the signing key. Never commit it, print its password, or make a new one to replace it: phones only accept updates signed with the same key.
- Only original designs: no characters, logos or artwork from films, games or anime.
- A new version number goes in `windows/build.sh`, `windows/app.rc`, `android/AndroidManifest.xml` (raise `versionCode` too) and `CHANGELOG.md`.
