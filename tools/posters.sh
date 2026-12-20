#!/bin/bash
# SPDX-License-Identifier: MIT
# Refresh the small offline gallery previews from the Metal renderer.
set -euo pipefail
cd "$(dirname "$0")/.."
R="${1:?provide Aether Veil.app}/Contents/Resources"
mkdir -p shared/art
for p in "$R"/*.png; do
  [[ "$p" == *-phone.png || "$p" == */veil_mark.png ]] && continue
  sips -Z 224 -s format jpeg -s formatOptions 93 "$p" --out shared/art/"$(basename "$p" .png)".jpg >/dev/null
done
