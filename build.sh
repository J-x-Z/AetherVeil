#!/bin/bash
# SPDX-License-Identifier: MIT
# Apple Silicon, Xcode command line tools, Python 3, AetherLang 0.3.2.
# ./build.sh [path/to/new-build-dir] builds locally, without installing.
set -euo pipefail
cd "$(dirname "$0")"
export LUMEN_BUILD="${1:-build}"
source tools/native.sh
APP="$B/Aether Veil.app"
if [[ -e "$APP" || -L "$APP" ]];then
    printf 'Already exists: %s. Specify a fresh build directory.\n' "$APP" >&2
    exit 1
fi
mkdir -p "$B"
python3 -B tools/join.py "$B"
aethc -I glass -O 2 --target aarch64-apple-macosx13.0.0 --emit-obj glass/bridge.aeth -o "$B/glass.o"
for file in field/*.aeth;do aethc check -I field "$file";done
aethc -I field -O 2 --target aarch64-apple-macosx13.0.0 --emit-obj field/native.aeth -o "$B/loom.o"
"${cc[@]}" tests/look.m "${libs[@]}" -o "$B/look"
C="$APP/Contents"
R="$C/Resources"
mkdir -p "$C/MacOS" "$R" "$B/phone"
plutil -lint mac/Info.plist
cp mac/Info.plist "$C/"
mkdir -p "$R/AetherGlass"
cp glass/{LICENSE,NOTICE,SOURCE.txt} "$R/AetherGlass/"
cp brand/AetherVeil.icns shared/art/veil_mark.png LICENSE AetherLang-LICENSE "$B/Lumen.metal" "$R/"
"${cc[@]}" mac/{main,desktop,menu,gallery}.m "${libs[@]}" "${appkit[@]}" -o "$C/MacOS/AetherVeil"
"$B/look" "$R" 416 234 -1 >"$B/desktop-posters.log"
"$B/look" "$B/phone" 120 260 -1 >"$B/phone-posters.log"
for f in "$B"/phone/*.png;do cp "$f" "$R/$(basename "$f" .png)-phone.png";done
codesign --force --sign - --options runtime --timestamp=none "$APP"
codesign --verify --strict --deep --verbose=2 "$APP"
printf 'Built %s\n' "$APP"
