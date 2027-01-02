#!/bin/bash
# The phone app's behaviour and drawing on an ordinary computer, no phone needed. Pictures go to android/out/tests.
# Ubuntu: apt install default-jdk (22 or later) libandroid-json-org-java libegl-mesa0 fonts-dejavu-core android-sdk-platform-23
set -e; cd "$(dirname "$0")/../.."; O=android/out/tests; A=android/src/app/vigil/eye; mkdir -p $O/engine; export LIBGL_ALWAYS_SOFTWARE=1
CP=${JSON_JAR:-/usr/share/java/json-android.jar}:${ANDROID_JAR:-/usr/lib/android-sdk/platforms/android-23/android.jar}
javac -nowarn -encoding UTF-8 -cp $CP -d $O $A/Eye.java $A/Settings.java $A/Painter.java $A/Update.java android/tests/EyeTest.java $(find android/tests/render -name '*.java')
if [ "$1" != pictures ]; then
  javac -nowarn -encoding UTF-8 -cp $CP -d $O/engine $A/Eye.java $A/Settings.java $A/VigilWallpaper.java $(find android/tests/engine -name '*.java'); java -cp $O/engine:$CP app.vigil.eye.EngineTest # the real wallpaper service, on stand-ins for Android's own classes
  java -cp $O:$CP app.vigil.eye.EyeTest & B=$!
fi
if [ $# -gt 1 ]; then S=("${@:2}"); else W='"density":320,"noise":100'; S=(classic='{}' low='{"gfx":1}' braille='{"chars":6}' dots='{"chars":7,"finish":1}' dragon-tap="{\"world\":1,\"bg_style\":1,\"companion\":1,$W}" web="{\"world\":2,\"theme\":4,\"bg_style\":2,\"companion\":2,\"eye_show\":true,$W}" falls="{\"world\":5,\"bg_style\":4,\"cursor_fx\":4,$W}"); fi
java --enable-native-access=ALL-UNNAMED -Djava.awt.headless=true -cp $O:$CP app.vigil.eye.PainterTest ${SIZE:-540 1170} $O "${S[@]}"
[ -z "$B" ] || wait $B
