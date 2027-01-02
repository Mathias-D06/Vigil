# Changelog

## 1.4.0 (1 January 2027)

Displays that show the same world now share it, and Vigil tells you when there is a new version.

- **Worlds reach across your displays (Windows):** set the same world on displays that touch and they become one place. The dragon, spider, scorpion and fireflies roam all of them and follow your cursor over the edge, a lighthouse lights the sea and clouds next door, and a gust carries on to the next dandelions. Displays of different sizes, and one above the other, work too
- **Update from inside Vigil (Windows):** when a new version is out, the settings window and the tray menu say so. Update downloads it, checks it, swaps it in and starts it again with your settings kept. Nothing is installed until you press Update
- **Coming from an older version (Windows):** versions before 1.4.0 cannot update themselves. Leave the old Vigil running, open the new `Vigil.exe` and say yes, and it takes the old one's place with your settings, presets and startup choice kept
- **Vigil now goes online for this (Windows and phone):** it asks GitHub for the latest version number, once a day on Windows and when you open the app on a phone. It sends nothing about you. On Windows you can switch it off on the Desktop page
- **Update notice (phone):** a new version is announced when you open Vigil, with a button that downloads it. Android asks before it installs anything
- **The lighthouse keeper's hut in Storm Beacon is whole:** only its roof used to show. Its walls and lit window are back, and the island is a little wider, with level ground for it to stand on

## 1.3.0 (1 January 2027)

The phone app catches up with the Windows app, and Night Scorpion is redrawn.

- **Full speed on phones that already had Vigil:** the old "Drop to 30 fps when left alone" was saved with your look, so 1.2.1 left it on. The update switches it off once. If you want it, switch it on again under Graphics
- **Pictures to pick from (web and phone):** worlds, eye styles, pupils, ready-made looks and presets show what they look like
- **Find a setting (web and phone):** the magnifying glass in the settings sheet goes straight to any setting by name
- **How the wallpaper is running (phone):** Graphics shows the frame rate and quality from the last time it was on your home screen
- **Battery saver (phone):** choose Carry on, Slow to 30 or Pause. Your old choice is kept
- **Reset keeps your quality settings (web and phone):** Reset now puts back only the eye and its look, as on Windows. Reset everything, under Eye, puts back the rest too
- **Night Scorpion has a head and fits its desert:** the scorpion now has a proper head with eyes and small jaws, and is a little over half its old size

## 1.2.1 (31 December 2026)

Desktop click fix, icon and taskbar switches, cleaner dragon coils, and full speed whenever the desktop is showing.

- **Fixed the wallpaper taking over the screen when you click the desktop (Windows):** the graphics driver treated the wallpaper as a fullscreen game, which hid the desktop icons and the taskbar
- **Hide the desktop icons or the taskbar (Windows):** two switches on the Desktop page and in the tray menu. Both come back when you switch them on again or quit Vigil
- **The dragon curls without folding flat:** its body now bends only so far at each joint, and where it crosses itself the part nearer the head lies on top
- **Full speed whenever the desktop is showing:** "Drop to 30 fps when left alone" now starts off by default (still available as an opt-in switch in Performance), Windows defaults to "Carry on" on battery instead of slowing to 30 fps, and Show Desktop (`Win+D`) no longer leaves Vigil paused behind maximised windows

## 1.2.0 (30 December 2026)

A look for each display, presets, smoother interaction and better performance, and a refined mobile UI.

- **Fixed the wallpaper not showing on Windows 11 (24H2 and later layout):** Vigil could say it was running while the desktop kept its old wallpaper, on every display. This also affected 1.1.0
- **Fixed Vigil failing to reopen after quitting on Windows:** a hidden-window paint request could trap the drawing thread and leave the old copy stuck half-closed while blocking new launches. Vigil now clears those paint requests cleanly, checks for quit while draining messages, and waits briefly when relaunched right as an older copy is closing
- **A look for each display (Windows):** with two or more displays, pick one at the top of the settings window and give it its own world, eye, colours or text. Displays you have not changed follow "All displays". Quality and frame rate stay shared. Vigil now remembers the monitor itself, so looks and switched-off displays stay with the right screen when Windows renumbers them
- **Presets (Windows, web and phone):** save up to 24 looks on the World page, then use, rename, replace or delete them. On Windows a preset can also hold every display at once
- **Quick reset and undo everywhere:** the Windows settings window has a Reset button beside Undo, and the web page and phone app now have Undo beside theirs. A reset never deletes presets
- **The eye you pick stays picked:** it is there again after a restart, and an eye picked in the phone app now shows on the wallpaper
- **Character count total, hardware recommendation and clamping hints (Windows, web and phone):** Character density (and Custom's Most characters across) now shows the live character count, marks the recommended column count for your graphics card and display on the slider track, and explains when a Quality preset or the screen's 4 px cell-width floor is holding it back. On Windows it uses real measured GPU time when one screen is active (falling back to a GPU/resolution estimate when paused or across multiple screens)
- **Smoother tap, click and swipe animations:** smoothed cursor/touch light and ripple following across Windows, Android and web, softened cursor-light fade-in and fade-out, fixed fake swipe velocity spikes between distant phone taps, smoothly woke the eyelid when showing the eye again in a living world, coalesced Android touch-move events without allocating per move, and added gentle gaze response to home-screen page swipes on Android
- **Refined mobile app UI:** kept the canvas full-screen while opening the settings sheet (lifting the eye smoothly with zero graphics reallocation), added live theme tinting with accessible button contrast, a single-row scrollable tab strip with a gliding highlight pill, a swipe-down bottom drawer with a grab handle, 2-column living world cards with colour dots, custom sliders and pill toggles, a floating toast pill, uniform inline SVG icons, `#04080a` Android system bars with overscroll disabled, and full `prefers-reduced-motion` support
- **More natural worlds:** Storm Beacon has rounded, lit storm clouds and thin, forked lightning that runs from the clouds to the sea and lights the clouds around it. The water in Parting Falls breaks into ragged edges, loose drops and foam around the cursor, then falls back together. The sparks in Night Scorpion are about a third of the size and gone in under a second. The Lightning cursor effect uses the new bolts everywhere
- **Lighter background work on Windows:** cached per-frame settings and uniform locations, switched the Windows app to per-scene shader compilation with an LRU cache (matching Android and web), skipped redundant context switches on single-display setups, exited window-coverage checks early, and stopped rebuilding the character atlas on unrelated slider drags
- **Smoother Android live wallpaper:** removed per-frame string, array and calendar allocations, added memoised settings lookups, cached the frame-rate hint reflection call, added `glInvalidateFramebuffer` hints for mobile tile GPUs, stopped rebuilding the atlas on unrelated setting changes, and removed unused `ascii.glsl`
- **Lower memory bandwidth on Windows and Android:** moved the scene and bloom downsample buffers to `RGB10_A2`
- **Lighter phone defaults:** new phone installs default to 60 fps and cap Ultra quality at 2×2 sampling (existing saves are untouched)
- **Faster shared shaders:** skipped sclera noise inside the iris, bounded the falling star-dust loop, skipped wave noise well above the waterline, moved desert wind noise inside the crest band, and skipped flat-area hashing on sharp character edges
- **Quieter settings windows and web panel:** stopped the idle orbit animation in the Windows settings window, relaxed its live preview when idle or unfocused, stopped unnecessary `panel.html` polling and resize relayouts while closed, and reused typed arrays and numeric scene keys in WebGL 2

## 1.1.0 (30 December 2026)

The first public version.

- 7 living worlds that fill the screen: Emerald Dragon, Crimson Web, Gravity Nebula, Storm Beacon, Parting Falls, Dandelion Field and Night Scorpion. They follow your cursor and answer clicks
- A switch to show the eye in a living world or put it away
- World colours, size, speed and detail, or your own mix of 8 backgrounds, 4 companions and 5 cursor effects
- A World page in the Windows settings window, and a World tab on the web page and in the Android app
- The Android app now draws with the same renderer as the other versions, so it has all of this too
- Span across displays (Windows): one eye or world stretched over all your displays

## 1.0.1 (29 December 2026)

Never published.

- Eye with 5 forms, 4 styles each, 10 ready-made looks and 12 character sets
- Windows app with its own settings window, Android app, Lively and Wallpaper Engine package, and web page

Fixed since the private 1.0.0:

- The eye stopped completely after about 36 hours of running
- A value out of range in the settings file crashed the Windows app
- Glitch storms showed eyes that were switched off
- Typing in a text box changed the eye's colours or style
- Choosing an eye while the wallpaper was paused or covered did nothing
- A graphics driver reset left the eye dead until the app was restarted
- A damaged settings file was wiped instead of being kept as a copy
- Two or more displays could halve the frame rate
- Using your own words dropped letters such as H on AMD Radeon graphics
- The settings window could wipe saved settings on fast startup, or leave the dock eye thumbnails on the old theme when pasting a share code
- Shader maths edge cases (negative `pow`, reversed `smoothstep`, `exp` overflow on portrait displays, and hourly animation wrap)
- Clicking to a new style now stays through unrelated slider changes while still giving way to picking a style or resetting
- Android wallpaper recovery after surface changes, screen rotation tilt mapping, Wallpaper Engine `"r g b"` colours, and Auto quality on displays that change refresh rate
