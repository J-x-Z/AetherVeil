#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/.."
export LUMEN_BUILD="${1:-build}"
source tools/native.sh
"${cc[@]}" tests/chime.m "${libs[@]}" -o "$B/checkchime"
MTL_DEBUG_LAYER=1 "$B/checkchime"
