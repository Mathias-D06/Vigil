# Vigil for Android

A live wallpaper written in plain Java and OpenGL ES 3. It has the same forms, styles and settings
as the other versions, drawn by an earlier and simpler renderer (`scene.glsl` and `ascii.glsl`).

- `Eye.java`: behaviour (gaze, blinks, taps, tilt). No Android code in it.
- `Painter.java`: OpenGL drawing and the character atlas.
- `VigilWallpaper.java`: the wallpaper service, frame pacing, sensors and auto quality.
- `ConfigActivity.java`: the configurator, a WebView showing `assets/index.html`.
- `Settings.java`: reads the configurator's saved settings.

`build.sh` needs `aapt`, `dalvik-exchange`, `zipalign`, `apksigner`, a JDK and an `android.jar`
(on Ubuntu: `apt install aapt apksigner zipalign dalvik-exchange android-sdk-platform-23`).

Set `VIGIL_KEY_PASS` before you build, or put `VIGIL_KEY_PASS=...` in `android/signing.local`, which git ignores. The first build makes `vigil.keystore`, your own signing key. It is ignored by git:
keep it private and keep a copy, because Android only accepts an update signed with the same key.
