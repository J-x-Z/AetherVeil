#!/bin/bash
# SPDX-License-Identifier: MIT
# Usage: tests/gallery.sh <build directory from build.sh>
set -euo pipefail
cd "$(dirname "$0")/.."
export LUMEN_BUILD="${1:-build}"
source tools/native.sh
testRoot=$(mktemp -d "$B/gallerytest.XXXXXXXX")
app="$testRoot/Check.app"
ditto "$B/Aether Veil.app" "$app"
plutil -replace CFBundleIdentifier -string local.aetherveil.integration "$app/Contents/Info.plist"
plutil -replace CFBundleExecutable -string AVCheck "$app/Contents/Info.plist"
mv "$app/Contents/MacOS/AetherVeil" "$testRoot/original"
"${cc[@]}" tests/gallery.m mac/{desktop,menu,gallery}.m "${libs[@]}" "${appkit[@]}" -o "$app/Contents/MacOS/AVCheck"
codesign --force --sign - --options runtime --timestamp=none "$app"
MTL_DEBUG_LAYER=1 "$app/Contents/MacOS/AVCheck" "$testRoot"
sips -g pixelWidth -g pixelHeight "$testRoot/export.png"
printf 'Test folder: %s\n' "$testRoot"
