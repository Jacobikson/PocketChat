#!/usr/bin/env bash
# Verify that a PocketChat Cardputer-Adv binary is a publishable app-only image.
#
# Usage: scripts/verify-release.sh [path-to-bin]
# Default target: release/PocketChat-Cardputer-ADV.bin
#
# Exits non-zero when the file is missing, is not an ESP32 application image,
# looks like a merged/full-flash image, or fails the ESP32-S3 image check.
set -euo pipefail

BIN="${1:-release/PocketChat-Cardputer-ADV.bin}"
MAX_APP_BYTES=2097152

fail() { printf 'FAIL: %s\n' "$1" >&2; exit 1; }
ok()   { printf '  ok  %s\n' "$1"; }

[ -f "$BIN" ] || fail "$BIN not found. Build with 'pio run -e cardputer-adv' and copy .pio/build/cardputer-adv/firmware.bin."

SIZE=$(stat -c %s "$BIN" 2>/dev/null || stat -f %z "$BIN")
MAGIC=$(od -An -tx1 -N1 "$BIN" | tr -d ' \n')

printf 'File:   %s\n' "$BIN"
printf 'Size:   %s bytes\n' "$SIZE"
printf 'SHA256: %s\n' "$(sha256sum "$BIN" | cut -d' ' -f1)"

[ "$MAGIC" = "e9" ] || fail "first byte is 0x$MAGIC, expected 0xe9 (not an ESP32 application image)"
ok "ESP32 application magic byte (0xE9)"

if [ "$SIZE" -gt "$MAX_APP_BYTES" ]; then
  fail "$SIZE bytes exceeds the ${MAX_APP_BYTES}-byte app limit — this looks like a merged/full-flash image"
fi
ok "app-sized image (not a merged/full-flash image)"

if command -v python3 >/dev/null 2>&1 && python3 -c "import esptool" >/dev/null 2>&1; then
  if ! INFO=$(python3 -m esptool --chip esp32s3 image-info "$BIN" 2>&1); then
    fail "esptool could not parse the image: $INFO"
  fi
  printf '%s\n' "$INFO"
  printf '%s\n' "$INFO" | grep -q "ESP32-S3" || fail "image is not targeted at ESP32-S3"
  ok "chip target ESP32-S3"
  # esptool exits 0 on some malformed images, so the reported status is what we gate on.
  printf '%s\n' "$INFO" | grep -q "Checksum: .*(valid)" || fail "ESP32-S3 image checksum is not valid"
  ok "image checksum valid"
  printf '%s\n' "$INFO" | grep -q "Validation hash: .*(valid)" || fail "ESP32-S3 validation hash is not valid"
  ok "validation hash valid"
else
  printf '  --  esptool not available; skipped chip/checksum validation.\n'
  printf '      Install it with: pip install esptool\n'
fi

# --- build reproducibility note -------------------------------------------
# This image embeds build time, toolchain identity, and ELF metadata, so a
# rebuild on another machine will not produce the same bytes. A release is
# therefore verified by this script (image validity) rather than by comparing
# hashes against a previous build. CI applies the same checks to the committed
# artifact on every run.

printf '\nPassed. Safe to publish as an M5Launcher/M5Burner app-only image.\n'
