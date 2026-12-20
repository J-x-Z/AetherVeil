#!/bin/bash
# Sourced from project root.
set -euo pipefail
B=${LUMEN_BUILD:-build}
cc=(xcrun clang -mmacosx-version-min=13.0 -fobjc-arc -O2 -Wall -Wextra -Werror -Imac -I"$B")
libs=(mac/render.m "$B/loom.o" -framework Metal -framework QuartzCore -framework Foundation -framework CoreGraphics -framework ImageIO)
appkit=("$B/glass.o" -framework AppKit -framework ServiceManagement -framework UniformTypeIdentifiers)
