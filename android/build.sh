#!/bin/bash
# AetherLang 0.3.2 + Android SDK 36 + JDK 17 + NDK r28 or newer.
# No Gradle daemon. Set VEIL_KEYSTORE and VEIL_KEY_PASS for release signing.
set -euo pipefail
cd "$(dirname "$0")/.."
B="${1:-build/phone}"
case "$B" in /*) ;; *) B="$PWD/$B" ;; esac
if [[ -e "$B" ]]; then echo "Use a new directory for this build." >&2;exit 1;fi
SDK="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
TOOLS="${BUILD_TOOLS:-$SDK/build-tools/36.0.0}"
JAR="${PLATFORM_JAR:-$SDK/platforms/android-36/android.jar}"
NDK="${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to the Android NDK root}"
case "$(uname -s)" in Darwin) host=darwin-x86_64;; Linux) host=linux-x86_64;; esac
CC="$NDK/toolchains/llvm/prebuilt/$host/bin/aarch64-linux-android29-clang"
KEY="${VEIL_KEYSTORE:-${DEBUG_KEYSTORE:-$HOME/.android/debug.keystore}}"
sign=()
if [[ -n "${VEIL_KEYSTORE:-}" ]];then
    : "${VEIL_KEY_PASS:?The release keystore requires a password}"
    sign+=(--ks-key-alias "${VEIL_KEY_ALIAS:-veil}" --ks-pass env:VEIL_KEY_PASS --key-pass env:VEIL_KEY_PASS)
    if [[ -n "${VEIL_LINEAGE:-}" ]];then
        sign+=(--lineage "$VEIL_LINEAGE" --rotation-min-sdk-version 28 --v1-signing-enabled false --v2-signing-enabled false)
    fi
else
    sign+=(--ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android)
fi
for path in "$TOOLS/aapt2" "$JAR" "$CC" "$KEY"; do test -f "$path" || { echo "File not found: $path";exit 1; };done
mkdir -p "$B"/{classes,dex,lib/arm64-v8a,gen,res/drawable-nodpi,assets/licenses}
cp -R android/res/* "$B/res/"
cp shared/art/{*.jpg,veil_mark.png} "$B/res/drawable-nodpi/"
cp glass/{LICENSE,NOTICE,SOURCE.txt} "$B/assets/licenses/"
cp LICENSE "$B/assets/licenses/AetherVeil-MIT.txt"
cp AetherLang-LICENSE "$B/assets/licenses/"
cp android/AndroidManifest.xml "$B/AndroidManifest.xml"
extra=()
tests=()
manifest_flags=()
if [[ "${2:-}" = "--test" ]];then
    extra=(-DAV_DIAGNOSTIC)
    # Isolate instrumentation from the installed service, its state and its signing key.
    manifest_flags=(--rename-manifest-package studio.fallenstar.aetherveil.qa --rename-instrumentation-target-package studio.fallenstar.aetherveil.qa)
    tests=(android/tests/*.java)
    python3 - "$B/AndroidManifest.xml" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); p.write_text(p.read_text().replace('</manifest>','<instrumentation android:name="studio.fallenstar.aetherveil.Check" android:targetPackage="studio.fallenstar.aetherveil"/>\n</manifest>'))
PY
fi
python3 -B tools/join.py "$B"
aethc -I field -O 2 --target aarch64-linux-android --emit-obj field/portable.aeth -o "$B/loom.o"
aethc -I glass -O 2 --target aarch64-linux-android --emit-obj glass/bridge.aeth -o "$B/glass.o"
"$CC" -std=gnu11 ${extra[@]+"${extra[@]}"} -O2 -fvisibility=hidden -shared -fPIC -Wall -Werror -I"$B" android/native.c "$B/loom.o" "$B/glass.o" -lGLESv3 -ljnigraphics -llog -lm -Wl,-z,max-page-size=16384 -Wl,-z,relro,-z,now -Wl,--no-undefined -Wl,-s -o "$B/lib/arm64-v8a/libaetherveil.so"
"$TOOLS/aapt2" compile --dir "$B/res" -o "$B/resources.zip"
"$TOOLS/aapt2" link ${manifest_flags[@]+"${manifest_flags[@]}"} --manifest "$B/AndroidManifest.xml" --java "$B/gen" -I "$JAR" -A "$B/assets" -o "$B/base.apk" "$B/resources.zip"
"$JAVA_HOME/bin/javac" --release 8 -encoding UTF-8 -classpath "$JAR" -d "$B/classes" "$B"/gen/studio/fallenstar/aetherveil/R.java android/src/*.java ${tests[@]+"${tests[@]}"}
"$JAVA_HOME/bin/jar" cf "$B/app.jar" -C "$B/classes" .
"$TOOLS/d8" --release --lib "$JAR" --min-api 29 --output "$B/dex" "$B/app.jar"
(cd "$B" && cp dex/classes.dex . && zip -q -0 base.apk classes.dex lib/arm64-v8a/libaetherveil.so)
"$TOOLS/zipalign" -P 16 -f 4 "$B/base.apk" "$B/aligned.apk"
"$TOOLS/apksigner" sign --ks "$KEY" "${sign[@]}" --v4-signing-enabled false --out "$B/Aether-Veil.apk" "$B/aligned.apk"
"$TOOLS/apksigner" verify --verbose "$B/Aether-Veil.apk"
"$TOOLS/zipalign" -c -P 16 4 "$B/Aether-Veil.apk"
ls -lh "$B/Aether-Veil.apk"
