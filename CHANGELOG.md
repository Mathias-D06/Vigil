# Changelog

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
