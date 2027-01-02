# Vigil

An eye drawn entirely in text characters that lives behind your desktop icons and watches your cursor.

![Vigil's eye following a cursor and blinking between iris, clock dial, galaxy and black hole forms in text characters](docs/hero.webp)

Click the desktop and it blinks into something else: an iris, a working clock, a circuit, a galaxy or a black hole.
It squints when you hover over it, its pupil tightens as you get close, and three quick clicks set off a glitch storm.

![Clock, radar, galaxy, black hole, thermal and blueprint versions of the eye](docs/forms.jpg)

## Versions

| Folder | What it is |
|---|---|
| [`windows/`](windows) | Standalone app for Windows 10 and 11. One exe, with its own settings window. C++17 and OpenGL 3.3 |
| [`android/`](android) | Live wallpaper for Android 8 and later. Reacts to taps and tilt. Java and OpenGL ES 3 |
| [`wallpaper/`](wallpaper) | For Lively Wallpaper, Wallpaper Engine and OBS. WebGL 2 |
| [`web/`](web) | The same eye in a browser, with a panel for designing your own |

A design made in one version can be copied to the others as a short code.

## What you can change

- 5 eyes with 4 styles each, and 5 pupil shapes
- 12 character sets, including braille, katakana and your own words
- 10 ready-made looks, such as an old terminal, print dots, a thermal camera and a blueprint
- 7 living worlds that fill the screen and react to you: a dragon in falling code, a spider on its web, a galaxy, a lighthouse in a storm, a waterfall, dandelions and a scorpion. The eye steps aside for them, or you can keep it
- The colours, size, speed and detail of a world, or your own mix of 8 backgrounds, 4 companions and 5 cursor effects
- A different world or eye on each display, or one stretched over all of them (Windows app only)
- Displays that show the same world share it: creatures walk from one to the next, and light and wind carry on (Windows app only)
- Presets: save the looks you like and switch between them with one click (Windows, web and Android)
- 6 colour themes, plus your own, and a separate theme for each eye if you like
- Quality from Low to Ultra, or Auto, which adjusts to your graphics card
- Frame rate limits from 30 to 240, or matched to your display

![Living worlds in action: Storm Beacon lightning, Parting Falls parting around the cursor, and Night Scorpion sparks](docs/worlds.webp)

*Living worlds: Storm Beacon, Parting Falls and Night Scorpion.*

![The 1.2.0 Windows settings window switching between living worlds, showing live character-count guidance, and bringing back the clock dial eye](docs/settings.webp)

*The Windows settings window: switching worlds, live character-count guidance and picking an eye from the dock.*

## Download

Get the Windows app, the Android app or the Lively and Wallpaper Engine package from [Releases](https://github.com/Mathias-D06/Vigil/releases/latest). Each release says how to install them.

From 1.4.0, the Windows and Android apps tell you when there is a new version. To do that they ask GitHub for the latest version number, which shows GitHub your IP address as any web page does, and nothing else about you. The Windows app asks once a day, and you can switch that off under Desktop. The Android app asks when you open it. Nothing is installed until you say so.

On anything older than 1.4.0, download it once by hand. On Windows, leave the old Vigil running, open the new `Vigil.exe` and say yes: it takes the old one's place. On Android, install the new `Vigil.apk` over the old one. Your settings are kept on both.

## Try it

Open `web/index.html` in a browser and press Customise. Nothing needs installing.

## Build it

| Version | Command | Needs |
|---|---|---|
| Windows | `windows/build.sh` on Linux or WSL | `mingw-w64`, `nlohmann-json3-dev` |
| Android | `android/build.sh` | See [`android/README.md`](android/README.md) |
| Lively, Wallpaper Engine and web | `python3 build.py` | Python 3 |

`build.py` writes `out/Vigil.zip`, which you drag straight into Lively. [`wallpaper/README.txt`](wallpaper/README.txt) has the steps for each program.

## How it works

Each frame takes four passes on the graphics card:

1. **Scene:** the eye or the living world is drawn at low resolution, with a few samples for each character.
2. **Characters:** each cell picks the character whose shape and brightness fit best, and avoids switching when two are close, so the picture doesn't flicker.
3. **Glow:** bright areas are blurred in steps and added back.
4. **Finish:** characters are drawn at full resolution, then the screen effects go on top.

The Windows app sits behind the icons, and it stops drawing when a window covers it, the PC is locked or the display is off.
The Android app draws the same four passes.

## Tests

| Command | What it checks |
|---|---|
| `python3 tests/test_wallpaper.py`, `test_graphics.py`, `test_fixes.py` | The engine, the web page and the wallpaper settings, in Chromium |
| `python3 windows/tests/ui_test.py` | The Windows settings window |
| `windows/tests/eye_test.cpp` | Days of running, odd settings, switched-off eyes |
| `windows/tests/*.sh` | The real exe under Wine |
| `bash android/tests/run.sh` | The Android app's behaviour and drawing, on Linux or WSL without a phone |

The Python tests need Playwright with Chromium. [`windows/tests/ui-scenarios.md`](windows/tests/ui-scenarios.md) lists every layer.

So far the Windows app has been tested on one laptop with AMD Radeon 880M graphics and under Wine, and the Android app only in simulators, not yet on a wide range of real PCs and phones. If something looks wrong, please open an issue and attach `%LOCALAPPDATA%\Vigil\vigil.log`.

## Licence

[MIT](LICENSE). Fonts and libraries by other people are listed in [`THIRD-PARTY.md`](THIRD-PARTY.md). Built with Claude.
