#!/usr/bin/env bash
# Refresh release/ from a successful PlatformIO build, then verify the result.
#
# Usage: scripts/sync-release.sh
#
# Copies the app-only image produced at .pio/build/cardputer-adv/firmware.bin,
# regenerates release/SHA256SUMS.txt, and runs scripts/verify-release.sh.
set -euo pipefail

cd "$(dirname "$0")/.."

SRC=.pio/build/cardputer-adv/firmware.bin
DEST=release/PocketChat-Cardputer-ADV.bin

[ -f "$SRC" ] || { echo "Missing $SRC. Run 'pio run -e cardputer-adv' first." >&2; exit 1; }

mkdir -p release
cp "$SRC" "$DEST"
( cd release && sha256sum "$(basename "$DEST")" > SHA256SUMS.txt )

echo "Copied build output to $DEST"
cat release/SHA256SUMS.txt
echo

bash scripts/verify-release.sh "$DEST"
