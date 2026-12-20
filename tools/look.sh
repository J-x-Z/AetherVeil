#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
B=${LUMEN_BUILD:-build}
python3 tools/join.py "$B"
if [[ ! -f "$B"/look || mac/render.m -nt "$B"/look || mac/render.h -nt "$B"/look || tests/look.m -nt "$B"/look || scenes.json -nt "$B"/look || classic/catalog.json -nt "$B"/look || classic/assets.h -nt "$B"/look || "$B"/loom.o -nt "$B"/look ]];then
xcrun clang -mmacosx-version-min=13 -fobjc-arc -O2 -Wall -Wextra -Werror -Imac -I"$B" mac/render.m tests/look.m "$B"/loom.o -framework Foundation -framework ImageIO -framework Metal -framework QuartzCore -framework CoreGraphics -o "$B"/look
fi
mkdir -p "$1"
"$B"/look "$@"
