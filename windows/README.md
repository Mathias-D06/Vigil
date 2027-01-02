# Vigil for Windows

A live wallpaper that needs nothing else installed. Windows 10 or 11, 64-bit, OpenGL 3.3.

## How it works
- `src/eye.hpp`: behaviour. No Windows or graphics code in it.
- `src/link.hpp`: displays that touch and show the same world share it. No Windows or graphics code in it.
- `src/painter.hpp`: four drawing passes. The eye or living world, then one pixel per character, then the glow, then the screen.
- `src/desktop.hpp`: finds the layer behind the icons (both the old layout and the Windows 11 24H2 one) and notices when it is covered.
- `src/webview.hpp`, `ui.src.html`: the settings window. It only uses memory while it is open.
- `src/update.hpp`: asks GitHub for the latest release, checks its `Vigil.exe` against the SHA-256 that GitHub gives, and changes the files over.
- `src/main.cpp`: tray, settings, frame pacing, automatic quality.

Settings live in `%APPDATA%\Vigil\settings.json`, and the log in `%LOCALAPPDATA%\Vigil\vigil.log`.
During an update, `Vigil.exe.update` and `Vigil.exe.before-update` appear beside `Vigil.exe` for a few seconds.

## Building
`./build.sh` on Linux or WSL (`apt install mingw-w64 nlohmann-json3-dev`). `assets/` already holds the built interface,
shaders and WebView2 loader, so the Python scripts are only needed if you change the shared engine (`../wallpaper/index.html`), the interface
(`ui.src.html`) or the thumbnails. Run `export.py`, `thumbs.py` and `ui_build.py` in that order; they need Playwright with Chromium, and Pillow.

## Credits
Atkinson Hyperlegible Next and Optician Sans (both SIL Open Font Licence). Motion timings from transitions.dev.
nlohmann/json (MIT). Microsoft WebView2 loader.

## Gemini Neon tests
`tests/ui-scenarios.md` lists every test layer.

Put `Vigil.exe` beside the `neon` folder and double-click `neon/Run Neon tests.cmd`. It needs the Antigravity CLI (`agy`), signed in.
It opens 16 small test windows for about five seconds each, then Neon reads the code and the pictures and writes `neon/neon-report.md`.
`-SkipReview` runs only the feature tests, and `-Model gemini-4-neon-xhigh` thinks for longer.
