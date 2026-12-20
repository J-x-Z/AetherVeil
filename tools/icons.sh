#!/bin/bash
# SPDX-License-Identifier: MIT
# Package one RGBA master for macOS, Windows and Android on a Mac.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
icons="$tmp/Veil.iconset"
mkdir -p "$icons" shared/art
for n in 16 24 32 48 64 128 256 512 1024; do
  sips -z "$n" "$n" brand/Veil.png --out "$tmp/$n.png" >/dev/null
done
for n in 16 32 128 256 512;do
  cp "$tmp/$n.png" "$icons/icon_${n}x${n}.png"
  cp "$tmp/$((2*n)).png" "$icons/icon_${n}x${n}@2x.png"
done
iconutil -c icns "$icons" -o brand/AetherVeil.icns
cp "$tmp/256.png" shared/art/veil_mark.png
python3 - "$tmp" <<'PY'
import sys,struct
from pathlib import Path
sizes=(16,24,32,48,64,128,256)
table=struct.pack("<HHH",0,1,len(sizes))
data=b''
for n in sizes:
    png=Path(sys.argv[1],f"{n}.png").read_bytes()
    table+=struct.pack("<BBBBHHII",n%256,n%256,0,0,1,32,len(png),6+16*len(sizes)+len(data))
    data+=png
Path("shared/art/veil.ico").write_bytes(table+data)
PY
