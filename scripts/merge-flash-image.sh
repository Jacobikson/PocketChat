#!/usr/bin/env bash
# Build the full-flash (merged) image that M5Burner and the M5Stack catalogue
# expect, next to the app-only image that M5Launcher expects.
#
# Usage: scripts/merge-flash-image.sh
#
# Why both exist
# --------------
# The two installers want different things:
#
#   M5Launcher  flashes an *application* image at 0x10000. The device already
#               has a bootloader and a partition table, so the app-only
#               firmware.bin is exactly right.
#
#   M5Burner    writes a *single* file at 0x0 ("burn(): addr = '0x000'"). If
#               that file is only the application, the bootloader and the
#               partition table are never written, the ROM has nothing to run,
#               and the device shows a black screen. M5Stack rejected the 2.5.0
#               catalogue entry for exactly this: "the firmware you uploaded
#               failed to boot the device".
#
# A merged image is that single file: bootloader at 0x0 (ESP32-S3; 0x1000 on
# older chips), partition table at 0x8000, the OTA selector at 0xe000, and the
# application at 0x10000, with the gaps filled with 0xFF so the device comes up
# as if it were factory-fresh.
set -euo pipefail

cd "$(dirname "$0")/.."

ENV_NAME=${PIO_ENV:-cardputer-adv}
BUILD=.pio/build/$ENV_NAME
OUT=release/PocketChat-Cardputer-ADV-merged.bin
ESPTOOL=${ESPTOOL:-python3 -m esptool}

# 0x0 on the ESP32-S3 (0x1000 on ESP32/ESP32-S2). This project targets the
# Cardputer's ESP32-S3 only; the guard below fails loudly if that ever changes.
BOOTLOADER_OFFSET=0x0

[ -f "$BUILD/firmware.bin" ]    || { echo "Missing $BUILD/firmware.bin. Run 'pio run -e $ENV_NAME' first." >&2; exit 1; }
[ -f "$BUILD/bootloader.bin" ]  || { echo "Missing $BUILD/bootloader.bin. Run 'pio run -e $ENV_NAME' first." >&2; exit 1; }
[ -f "$BUILD/partitions.bin" ]  || { echo "Missing $BUILD/partitions.bin. Run 'pio run -e $ENV_NAME' first." >&2; exit 1; }

# The bootloader must be an ESP image built for the S3, which is what makes 0x0
# the right offset. Checked here rather than assumed.
# esptool's output goes to a file first: piping it into `grep -q` lets grep exit
# on the first match, and with pipefail the SIGPIPE esptool then gets reads as a
# failure — a guard that fires on a perfectly good bootloader.
BOOT_INFO=$(mktemp)
APP_INFO=$(mktemp)
APP_SLICE=$(mktemp)
trap 'rm -f "$BOOT_INFO" "$APP_INFO" "$APP_SLICE"' EXIT
$ESPTOOL --chip esp32s3 image-info "$BUILD/bootloader.bin" >"$BOOT_INFO" 2>&1 || true
if ! grep -q "ESP32-S3" "$BOOT_INFO"; then
  echo "FAIL: $BUILD/bootloader.bin is not an ESP32-S3 bootloader; refusing to merge at $BOOTLOADER_OFFSET." >&2
  exit 1
fi

# boot_app0.bin initialises the otadata sector so the second-stage bootloader
# picks the first application slot. It is optional in a merged image — a blank
# (0xFF) otadata falls back to the first app in the partition table — so a
# missing file is a note, not a failure.
BOOT_APP0=""
for candidate in \
  "$BUILD/boot_app0.bin" \
  "${HOME:-/root}/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"
do
  [ -f "$candidate" ] && { BOOT_APP0=$candidate; break; }
done
if [ -z "$BOOT_APP0" ]; then
  BOOT_APP0=$(find "${HOME:-/root}/.platformio/packages" -name boot_app0.bin -print -quit 2>/dev/null || true)
fi

# The segments must not overlap, or merge_bin fails with a message that says
# nothing about which file is too big. The bootloader has 32 KB before the
# partition table; anything larger is not a bootloader.
BL_SIZE=$(stat -c %s "$BUILD/bootloader.bin")
if [ "$BL_SIZE" -gt $((0x8000 - BOOTLOADER_OFFSET)) ]; then
  echo "FAIL: $BUILD/bootloader.bin is $BL_SIZE bytes and would overlap the partition table at 0x8000." >&2
  exit 1
fi

SEGMENTS=(
  "$BOOTLOADER_OFFSET" "$BUILD/bootloader.bin"
  0x8000 "$BUILD/partitions.bin"
)
if [ -n "$BOOT_APP0" ]; then
  SEGMENTS+=(0xe000 "$BOOT_APP0")
  echo "OTA selector: $BOOT_APP0"
else
  echo "::warning title=No boot_app0.bin::Merging without the OTA selector; a blank otadata falls back to app0."
fi
SEGMENTS+=(0x10000 "$BUILD/firmware.bin")

mkdir -p "$(dirname "$OUT")"
# Flash parameters are taken from the application image itself: DIO / 80 MHz /
# 8 MB is what this board and board_build.flash_size=8MB produce, and what the
# app image reports under esptool image-info.
$ESPTOOL --chip esp32s3 merge-bin \
  --output "$OUT" \
  --format raw \
  --flash-mode dio \
  --flash-freq 80m \
  --flash-size 8MB \
  "${SEGMENTS[@]}"

echo "Merged image: $OUT ($(stat -c %s "$OUT") bytes)"

# --- verify what was produced ------------------------------------------------
fail() { printf 'FAIL: %s\n' "$1" >&2; exit 1; }

PT=$(od -An -tx1 -j $((0x8000)) -N2 "$OUT" | tr -d ' \n')
[ "$PT" = "aa50" ] || fail "no partition table at 0x8000 (found 0x$PT)"

# The application slice has to be the exact file that went in, at 0x10000.
tail -c +$((0x10000 + 1)) "$OUT" > "$APP_SLICE"
head -c "$(stat -c %s "$BUILD/firmware.bin")" "$APP_SLICE" > "$APP_SLICE.app"
mv "$APP_SLICE.app" "$APP_SLICE"
if ! cmp -s "$APP_SLICE" "$BUILD/firmware.bin"; then
  fail "the bytes at 0x10000 are not the application image"
fi
$ESPTOOL --chip esp32s3 image-info "$APP_SLICE" >"$APP_INFO" 2>&1 || true
grep -q "Checksum: .*(valid)" "$APP_INFO" || fail "the application at 0x10000 has an invalid checksum"

VERSION=$(sed -n 's/.*POCKETCHAT_VERSION = "\([^"]*\)".*/\1/p' src/main.cpp)
grep -qF "$VERSION" "$OUT" || fail "the merged image does not contain the version string '$VERSION'"

# The merged file starts at 0x0, so its first byte is the bootloader's magic,
# and esptool has to see the bootloader there — not the application.
[ "$(od -An -tx1 -N1 "$OUT" | tr -d ' \n')" = "e9" ] || fail "merged image does not start with an ESP image header"
MERGED_INFO=$(mktemp)
$ESPTOOL --chip esp32s3 image-info "$OUT" >"$MERGED_INFO" 2>&1 || true
grep -q "Chip ID: 9 (ESP32-S3)" "$MERGED_INFO" \
  || fail "the image at 0x0 is not an ESP32-S3 bootloader; M5Burner would flash it at 0x0 and the device would not boot"
rm -f "$MERGED_INFO"

printf '  ok  bootloader at %s, partition table at 0x8000, app at 0x10000\n' "$BOOTLOADER_OFFSET"
printf '  ok  image at 0x0 is an ESP32-S3 bootloader (what M5Burner boots from)\n' 
printf '  ok  application bytes match %s\n' "$BUILD/firmware.bin"
printf '  ok  version string %s present\n' "$VERSION"
printf '\nSafe to upload to M5Burner / the M5Stack firmware catalogue. Flash at 0x0.\n'
