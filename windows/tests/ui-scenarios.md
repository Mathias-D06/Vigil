# UI testing (Cua Driver)

## Test layers
| Layer | What it covers | How to run |
|---|---|---|
| Behaviour | Days of running, switched-off eyes, odd settings | `tests/eye_test.cpp` (command at the top of the file) |
| Displays and presets | A look for each display, presets, reset and undo, with nothing drawn | `python3 tests/displays_test.py` |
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
1. Open the settings window. Expect the page bar, the dock and the World page within about three seconds, even the first time, then the live eye filling the window and a frame rate at the top of the right panel.
2. Press each eye in the dock. Expect the big name to unscramble into the new one, the styles on the right to change, and the log to show `eye: form N`.
3. On Look, press Fine braille. Expect the preview and the wallpaper to switch to dots.
4. On Colour, press Solar. Expect the whole window, title bar included, to turn warm.
5. Drag Eye size on Behaviour, and pull past the end. Expect the row to stretch and spring back and the preview to grow, then press Undo and expect it to go back.
6. On Performance, press 60, then Match display. Expect the figure and graph to follow within a second or two.
7. On Desktop, press Copy code, change the theme, paste the code. Expect the old theme back.
8. Press Ctrl K, type "twist", press Enter. Expect the galaxy eye, with Twist outlined in the right panel, and no change to colours while typing.
9. On World, press Emerald Dragon, then Crimson Web. Expect the chosen world to be outlined and to fill the window without the eye, its name in the corner, and Crimson Web to turn the window rose.
10. Under Mix your own, press Lighthouse, Lightning and Scorpion. Expect each to show within a second, all three to be saved, the name to change to "Your mix", and no world to stay outlined.
11. Turn on Show the eye. Expect the world to keep moving, "Getting the picture ready…" in the corner, and the eye over the world when that goes away (up to ten seconds, the first time only). Turn it off, go to the Eye page and expect "The eye is away", then press Dial in the dock and expect the eye back as a clock.
12. On Desktop, turn on Span across displays, then press Undo. Expect the switch to go back off.
13. Start with `--windowed=560x340 --screens=2`, then run `Vigil.exe --test-mode` again for the settings window. Press Storm Beacon, then display 2, then Parting Falls. Expect a different world in each test window and a dot beside the 2.
14. Press Save all displays, press Reset, then the saved preset. Expect both windows to go to the original eye, then both worlds to come back.
15. Pick display 2 and press Reset, then Undo. Expect only the second window to change and change back. Press Follow all and expect it to match the first.
16. With a pretend release (`--updates=http://127.0.0.1:<port>/latest`, as `tests/update_test.py` serves it): open the settings window. Expect "Vigil 9.9.9 is ready" at the top of the right panel. Press What’s new and expect the log to name the page, with no browser opened.
17. Press Update while the download is cut off. Expect the reason and Try again. Press it with the download whole, and expect the percentage to rise, then Vigil to restart, open its settings again and say "Vigil is now 9.9.9".
18. On Desktop, turn off Check for updates while the notice shows. Expect the notice to go.
19. Close the window. Expect the eye to keep running and the browser processes to disappear.

## Never press
- Show desktop icons and Show taskbar, unless Vigil was started with `--windowed`: otherwise they hide the real ones
- Start with Windows (outside test mode it changes a startup entry)
- Open settings folder (opens File Explorer)
- Quit Vigil, until the last step

## Foreground-only steps, for you
- Two real displays: give each its own world, unplug one and plug it back in, and swap which is the main display. Each should keep its own look
- Span across displays with two or more displays: the eye, and then a living world, should run across the join without a break
- Clicking empty desktop and clicking an icon, to check only the first changes the eye
- Click empty desktop, then look at the screen itself: the icons and the taskbar must stay. An ordinary screenshot shows them even when the graphics driver has hidden them. Desktop duplication (`ffmpeg -f lavfi -i ddagrab`) shows what is really there
- The tray icon and its menu
- With an older Vigil running, open the new one: it should ask before it replaces it, and No should only bring up the older one
- Two real displays with the same world: the creature should walk from one to the other, in line, and follow the cursor across
- Starting a fullscreen game or video: GPU use for Vigil should fall to 0% in Task Manager
- Locking the PC, unplugging the laptop, plugging in a second monitor
- Restarting Explorer from Task Manager: the eye should come back by itself
