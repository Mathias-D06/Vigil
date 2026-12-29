# Vigil

An eye drawn in text characters, as a live wallpaper for Windows, Android, Lively and Wallpaper Engine, and as a web page. `README.md` says what it does; this file says how to change it safely. If there is a `HANDOFF.md`, read it first: it holds the current state of the work.

## Where things are

| Part | Edit this | Built from it, never edit by hand |
|---|---|---|
| Drawing engine and wallpaper | `wallpaper/index.html` | `windows/assets/*.glsl`, `windows/assets/tables.json` |
| Settings list | `schema.json` | `wallpaper/LivelyProperties.json`, `wallpaper/project.json` |
| Web page | `web/panel.html` | `web/index.html` |
| Windows settings window | `windows/ui.src.html` | `windows/assets/ui.html` |
| Windows app | `windows/src/` | `windows/out/Vigil.exe` |
| Android app | `android/src/`, `android/assets/` | `android/out/Vigil.apk` |

The eye's behaviour is written three times: in `wallpaper/index.html` (JavaScript), `windows/src/eye.hpp` (C++) and `android/src/app/vigil/eye/Eye.java`. Change all three together. Android has its own older shaders, so new effects from the main engine don't carry over to it.

## After a change

| Changed | Run, in this order |
|---|---|
| `wallpaper/index.html` or `schema.json` | `python3 build.py`, `python3 windows/export.py`, `python3 windows/ui_build.py`, `bash windows/build.sh` |
| `web/panel.html` | `python3 build.py` |
| `windows/ui.src.html` | `python3 windows/ui_build.py`, `bash windows/build.sh` |
| `windows/src/` | `bash windows/build.sh` |
| `android/` | `bash android/build.sh` |

The two `build.sh` scripts need Linux or WSL. What to install is in `windows/README.md` and `android/README.md`.

## Tests

- Engine, web page and settings: `python3 tests/test_fixes.py`, `tests/test_wallpaper.py`, `tests/test_graphics.py`
- Windows settings window: `python3 windows/tests/ui_test.py`
- Eye behaviour: `windows/tests/eye_test.cpp`, with the command on its first line
- The real exe under Wine: `windows/tests/*.sh`
- The real exe on Windows: `powershell -ExecutionPolicy Bypass -File windows/neon/neon.ps1 -SkipReview -Vigil <path to Vigil.exe>` opens 16 small windows and saves a picture and log of each
- Clicking through the app: `windows/tests/ui-scenarios.md`, including what never to press

Read the output of the Python tests, not only the exit code: some print results for you to judge.

## Rules

- Test with `Vigil.exe --test-mode --settings=<a temporary file>`, so the person's own settings and startup entry are left alone.
- Hold every number from a file or a share code to its range (`LIM` in the engine, `lim` in `tables.json`).
- Clocks and animation phases are doubles. As floats they stop after about 36 hours of running.
- The app must cost nothing while hidden: covered, locked, display off or paused.
- `android/vigil.keystore` is the signing key. Never commit it, print its password, or make a new one to replace it: phones only accept updates signed with the same key.
- Only original designs: no characters, logos or artwork from films, games or anime.
- A new version number goes in `windows/build.sh`, `windows/app.rc`, `android/AndroidManifest.xml` (raise `versionCode` too) and `CHANGELOG.md`.
