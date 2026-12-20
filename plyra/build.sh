#!/bin/bash
# SPDX-License-Identifier: MIT
# Build a relocatable ARM64 Godot extension with the installed 4.7+ ABI header.
set -euo pipefail
cd "$(dirname "$0")/.."
GODOT="${GODOT:-/Applications/Godot.app/Contents/MacOS/Godot}"
OUT="${1:-build/plyra}"
mkdir -p "$OUT/aether_veil"
B=$(cd "$OUT" && pwd)
D="$B/aether_veil"
(cd "$B" && "$GODOT" --headless --dump-gdextension-interface)
common=(-O2 -std=c11 -fPIC -fvisibility=hidden -Wall -Wextra -Werror -I"$B")
arch=aarch64-apple-macosx13.0.0
aethc -I field -O 2 --target "$arch" --emit-obj field/portable.aeth -o "$B/field-mac.o"
xcrun clang -dynamiclib -arch arm64 -mmacosx-version-min=13.0 "${common[@]}" plyra/extension.c plyra/av_field.c "$B/field-mac.o" \
    -Wl,-exported_symbols_list,plyra/exports.macos -Wl,-install_name,@rpath/libaether_veil.dylib -o "$D/libaether_veil.dylib"
codesign --force --sign - --timestamp=none "$D/libaether_veil.dylib"
if [[ "${VEIL_MAC_ONLY:-0}" != 1 ]];then
    arch=aarch64-linux-gnu
    aethc -I field -O 2 --target "$arch" --emit-obj field/portable.aeth -o "$B/field-linux.o"
    for name in av_field extension;do
        clang --target="$arch" -ffreestanding "${common[@]}" -c "plyra/$name.c" -o "$B/$name.o"
    done
    # ELF sidecar loaded by the Linux ARM64 Godot process (libm and libc already loaded).
    ld.lld -m aarch64elf -shared -z relro -z now -z noexecstack -z max-page-size=65536 \
        -soname libaether_veil.so --version-script=plyra/exports.map "$B/"{av_field,extension,field-linux}.o -o "$D/libaether_veil.so"
    NDK="${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME}"
    aethc -I field -O 2 --target aarch64-linux-android --emit-obj field/portable.aeth -o "$B/field-android.o"
    "$NDK/toolchains/llvm/prebuilt/darwin-x86_64/bin/aarch64-linux-android29-clang" "${common[@]}" \
        -shared -Wl,--version-script=plyra/exports.map,-z,relro,-z,now,-z,max-page-size=16384,--no-undefined \
        plyra/extension.c plyra/av_field.c "$B/field-android.o" -lm -o "$D/libaether_veil_android.so"
fi
cp plyra/{aether_veil.gdextension,av_field.h,veil.gd,README.md} LICENSE AetherLang-LICENSE "$D/"
head -n 29 "$B/gdextension_interface.h" > "$D/Godot-LICENSE"
python3 - "$D" <<'PY'
import sys,json,hashlib
from pathlib import Path
d=Path(sys.argv[1])
keys=[s[0] for s in json.loads(Path("scenes.json").read_text())]+[s['id'] for s in json.loads(Path("classic/catalog.json").read_text())]
assert len(keys)==22 and keys[12:14]==['taiji','sigil']
script=(d/'veil.gd').read_text()
assert json.dumps(keys) in script, 'Update the ordered keys in veil.gd to match the native scene IDs.'
for name in ['aether_veil.gdextension','libaether_veil.dylib','libaether_veil.so','libaether_veil_android.so']:
    path=d/name
    hash_value=hashlib.sha256(path.read_bytes()).hexdigest() if path.exists() else ''
    script=script.replace('@'+name+'@',hash_value)
(d/'veil.gd').write_text(script)
PY
cp plyra/test.gd "$B/"
printf 'config_version=5\n[application]\nconfig/name="Veil interface test"\n' > "$B/project.godot"
"$GODOT" --headless --path "$B" --script res://test.gd
