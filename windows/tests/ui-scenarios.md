# UI testing (Cua Driver)

## Test layers
| Layer | What it covers | How to run |
|---|---|---|
| Behaviour | Days of running, switched-off eyes, odd settings | `tests/eye_test.cpp` (command at the top of the file) |
| Interface | Every page of the settings window with a stand-in for the wallpaper | `python3 tests/ui_test.py` |
| Real app, Wine | Drawing, clicks, frame limits, live settings | `tests/live.sh`, `tests/run.sh` |
| Faults, Wine | Driver reset, damaged settings file, nonsense values | `tests/faults.sh` |
| Desktop, Wine | Sitting behind icons in both Windows layouts, pausing, Explorer restart | `tests/desktop.sh classic` and `raised` |
| Real PC and Gemini Neon | 16 features with pictures and frame rates, then a review of the code | `neon/Run Neon tests.cmd` |
| Cua click-throughs | The settings window inside real Windows, with WebView2 | the list below |

Launch with `Vigil.exe --test-mode --windowed=960x540` to get the eye in an ordinary window titled **Vigil test**.
Add `--settings=C:\temp\vigil.json` so your real settings are left alone. The log is `%LOCALAPPDATA%\Vigil\vigil.log`.
In test mode Vigil uses a fixed random seed, never changes startup settings and reloads the settings file when it changes.
The settings window is titled **Vigil**. Open it by running `Vigil.exe --test-mode` with no `--windowed`.

## Scenarios
1. Open the settings window. Expect the live eye filling the window, a floating page bar, five round eyes in the dock, and a frame rate at the top of the right panel.
2. Press each eye in the dock. Expect the big name to unscramble into the new one, the styles on the right to change, and the log to show `eye: form N`.
3. On Look, press Fine braille. Expect the preview and the wallpaper to switch to dots.
4. On Colour, press Solar. Expect the whole window, title bar included, to turn warm.
5. Drag Eye size on Behaviour, and pull past the end. Expect the row to stretch and spring back and the preview to grow, then press Undo and expect it to go back.
6. On Performance, press 60, then Match display. Expect the figure and graph to follow within a second or two.
7. On Desktop, press Copy code, change the theme, paste the code. Expect the old theme back.
8. Press Ctrl K, type "twist", press Enter. Expect the galaxy eye, with Twist outlined in the right panel, and no change to colours while typing.
9. On Look, press Emerald Dragon, then Crimson Web. Expect the chosen world to be outlined, the background and companion to change, and Crimson Web to turn the window rose.
10. On Behaviour, press Waves, Lightning and Spider. Expect each to show at once and all three to be saved.
11. On Desktop, turn on Span across displays, then press Undo. Expect the switch to go back off.
12. Close the window. Expect the eye to keep running and the browser processes to disappear.

## Never press
- Start with Windows (outside test mode it changes a startup entry)
- Open settings folder (opens File Explorer)
- Quit Vigil, until the last step

## Foreground-only steps, for you
- Span across displays with two or more displays: the eye should run across the join without a break
- Clicking empty desktop and clicking an icon, to check only the first changes the eye
- The tray icon and its menu
- Starting a fullscreen game or video: GPU use for Vigil should fall to 0% in Task Manager
- Locking the PC, unplugging the laptop, plugging in a second monitor
- Restarting Explorer from Task Manager: the eye should come back by itself
