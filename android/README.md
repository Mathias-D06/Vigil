# Vigil for Android

A live wallpaper written in plain Java and OpenGL ES 3. It has the same forms, styles and settings
as the other versions, and draws them with the same four shaders: `scene.glsl`, `cells.glsl`, `bloom.glsl` and `compose.glsl`.
`../windows/export.py` writes those, and `../build.py` writes `assets/index.html`, so don't edit them here.

- `Eye.java`: behaviour (gaze, blinks, taps, tilt). No Android code in it.
- `Painter.java`: OpenGL drawing and the character atlas. It builds the scene shader for just the world in use, as building all of them together is slow.
- `VigilWallpaper.java`: the wallpaper service, frame pacing, sensors and auto quality.
- `ConfigActivity.java`: the configurator, a WebView showing `assets/index.html`.
- `Update.java`: asks GitHub whether a newer version is out, only while the configurator is open. It is the one thing the internet permission is for.
- `Settings.java`: reads the configurator's saved settings.

`build.sh` needs `aapt`, `dalvik-exchange`, `zipalign`, `apksigner`, a JDK and an `android.jar`
(on Ubuntu: `apt install aapt apksigner zipalign dalvik-exchange android-sdk-platform-23`).

`tests/run.sh` runs the behaviour, the real `VigilWallpaper.java` (on stand-ins for Android's classes in `tests/engine`) and the real `Painter.java` on Linux or WSL without a phone, and saves pictures in `out/tests`.
What it needs is at the top of the file.

Set `VIGIL_KEY_PASS` before you build, or put `VIGIL_KEY_PASS=...` in `android/signing.local`, which git ignores. The first build makes `vigil.keystore`, your own signing key. It is ignored by git:
keep it private and keep a copy, because Android only accepts an update signed with the same key.
