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

# Both images are published, so both are checksummed: the app-only one for
# M5Launcher, and the merged one that scripts/merge-flash-image.sh produces for
# M5Burner. Listing the merged file before it exists would be a lie, so it is
# added only when present.
MERGED=release/PocketChat-Cardputer-ADV-merged.bin
# `[ -f x ] && cmd` as the last statement in a group returns 1 when the file is
# absent, and with `set -e` that fails the whole build. The merged image is
# produced by the *next* step, so it is genuinely absent here on a first run.
( cd release &&
  {
    sha256sum "$(basename "$DEST")"
    if [ -f "$(basename "$MERGED")" ]; then sha256sum "$(basename "$MERGED")"; fi
  } > SHA256SUMS.txt )

echo "Copied build output to $DEST"
cat release/SHA256SUMS.txt
echo

bash scripts/verify-release.sh "$DEST"
