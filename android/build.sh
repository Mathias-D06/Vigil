#!/bin/bash
# Builds Vigil.apk with the plain Android command-line tools
set -e; cd "$(dirname "$0")"; unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
JAR=${ANDROID_JAR:-/usr/lib/android-sdk/platforms/android-23/android.jar}; mkdir -p out/classes out/gen
aapt package -f -m -J out/gen -M AndroidManifest.xml -S res -A assets -I $JAR --min-sdk-version 26 --target-sdk-version 34 -0 arsc -F out/raw.apk
javac -nowarn -Xlint:-options -encoding UTF-8 -source 8 -target 8 -bootclasspath $JAR -d out/classes $(find src out/gen -name '*.java')
dalvik-exchange --dex --min-sdk-version=26 --output=out/classes.dex out/classes
(cd out && aapt add -f raw.apk classes.dex >/dev/null)
zipalign -f 4 out/raw.apk out/aligned.apk
[ -f signing.local ] && . ./signing.local   # private, ignored by git: VIGIL_KEY_PASS=...
PASS=${VIGIL_KEY_PASS:?set VIGIL_KEY_PASS to the password for vigil.keystore (any new one the first time)}; export VIGIL_KEY_PASS
[ -f vigil.keystore ] || keytool -genkeypair -keystore vigil.keystore -storepass "$PASS" -keypass "$PASS" -alias vigil -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Vigil" 2>/dev/null
apksigner sign --ks vigil.keystore --ks-pass env:VIGIL_KEY_PASS --out out/Vigil.apk out/aligned.apk
apksigner verify --print-certs -v out/Vigil.apk | head -6; ls -la out/Vigil.apk
