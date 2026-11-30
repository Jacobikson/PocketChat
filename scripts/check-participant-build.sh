#!/usr/bin/env bash
# Guard the participant build's security boundary.
#
# Usage: scripts/check-participant-build.sh
#
# The participant firmware is built with POCKETCHAT_ADMIN=0. In that
# configuration it must not contain any routine capable of wrapping a
# private-room key for a third party. This script preprocesses src/main.cpp
# with that macro and fails if such a symbol survives.
#
# Runs in CI before the PlatformIO build, so a regression is caught even when
# the build itself would succeed.
set -euo pipefail

cd "$(dirname "$0")/.."

SRC=${SRC:-src/main.cpp}
OUT=$(mktemp)
STUBS=$(mktemp -d)
trap 'rm -f "$OUT"; rm -rf "$STUBS"' EXIT

[ -f "$SRC" ] || { echo "FAIL: $SRC not found" >&2; exit 1; }

# Empty headers let the preprocessor run without the ESP32 toolchain. Local
# headers are real files on disk, so only the angle-bracket includes are stubbed,
# and those are collected from every source file, not just the entry point.
{
  grep -hoP '#include\s*<\K[^>]+' "$SRC" src/*.h src/*.cpp 2>/dev/null
} | sort -u | while read -r h; do
  mkdir -p "$STUBS/$(dirname "$h")"
  : > "$STUBS/$h"
done

if ! gcc -x c++ -E -P -DPOCKETCHAT_ADMIN=0 -I "$STUBS" -I "$(dirname "$SRC")" "$SRC" -o "$OUT" 2>"$OUT.err"; then
  echo "FAIL: preprocessing $SRC failed" >&2
  cat "$OUT.err" >&2
  exit 1
fi

# Symbols that must not exist in a participant image.
FORBIDDEN=(
  ecdhToAdmin
  ecdhFromClient
  decryptAdminKey
  signAdminData
  signAdminEvent
  signAdminNotice
  signAdminMute
  POCKETCHAT_ADMIN_PRIVATE_SCALAR
)

# Participant-only screens. These exist for every user, so if one of them stops
# being reachable from the participant build it is dead code that ships as an
# unreachable screen. This caught MODE_ABOUT landing inside the admin block.
# Each entry is an exact call that must appear in the preprocessed participant
# source. Matching the call, not the bare name, matters: MODE_ABOUT still appears
# in the enum and in the settings key handler even when drawScreen() never
# dispatches to it, which is exactly the bug this guards against.
PARTICIPANT_CALLS=(
  "case MODE_ABOUT:drawAbout();"
  "case MODE_SETTINGS:drawSettings();"
  "case MODE_NETWORK:drawNetworkSettings();"
  # The LoRa transport is a participant feature; it must be dispatched in both
  # the send path and the receive path or the mode ships as a dead end.
  "return lora::enqueue(data,len);"
  "lora::poll(onLoRaFrame);"
)

# Symbols that must still exist: verification of signed notices only.
REQUIRED=(
  verifyAdminData
  POCKETCHAT_ADMIN_PUBLIC_POINT
  sendAdminKeyEnvelope
)

# Every tr("...") key must exist in the translation table. When a label is
# reworded, an unchanged call site silently falls back to English for the other
# four languages — the screen still renders, so nothing looks broken in English.
MISSING_KEYS=""
if command -v python3 >/dev/null 2>&1; then
  MISSING_KEYS=$(python3 - "$SRC" "$(dirname "$SRC")/i18n.h" <<'PYEOF'
import re, sys
main_src, i18n = sys.argv[1], sys.argv[2]
keys = set(re.findall(r'\{"([^"]*)"', open(i18n, encoding="utf-8").read()))
used = set(re.findall(r'tr\("([^"]*)"\)', open(main_src, encoding="utf-8").read()))
missing = sorted(u for u in used if u not in keys)
for m in missing:
    print(m)
PYEOF
  )
fi

fail=0

echo "Participant build (POCKETCHAT_ADMIN=0) — checking what is compiled in"

if [ -n "$MISSING_KEYS" ]; then
  while IFS= read -r key; do
    [ -n "$key" ] || continue
    echo "FAIL: tr(\"$key\") has no entry in i18n.h — it renders as English in all five languages" >&2
  done <<< "$MISSING_KEYS"
  fail=1
fi

for call in "${PARTICIPANT_CALLS[@]}"; do
  if ! grep -qF "$call" "$OUT"; then
    echo "FAIL: '$call' is missing from the participant build — that screen is unreachable in the participant build" >&2
    fail=1
  fi
done
for sym in "${FORBIDDEN[@]}"; do
  count=$(grep -c "$sym" "$OUT" || true)
  if [ "$count" != "0" ]; then
    printf '  FAIL  %-32s present (%s references)\n' "$sym" "$count"
    fail=1
  else
    printf '  ok    %-32s excluded\n' "$sym"
  fi
done

for sym in "${REQUIRED[@]}"; do
  count=$(grep -c "$sym" "$OUT" || true)
  if [ "$count" = "0" ]; then
    printf '  FAIL  %-32s missing\n' "$sym"
    fail=1
  else
    printf '  ok    %-32s present\n' "$sym"
  fi
done

# The stub must be the only definition of the envelope sender.
if grep -q "static bool sendAdminKeyEnvelope(){return false;}" "$OUT"; then
  echo "  ok    key-envelope sender is an inert stub"
else
  echo "  FAIL  key-envelope sender is not the inert participant stub"
  fail=1
fi

if grep -q "mbedtls_ecdh_gen_public" "$OUT"; then
  echo "  FAIL  participant build still generates ECDH keypairs for a peer"
  fail=1
else
  echo "  ok    no ECDH key generation in participant build"
fi

if [ "$fail" != "0" ]; then
  echo
  echo "FAILED: the participant build would contain a key-disclosure path."
  exit 1
fi

echo
echo "Passed: participant build verifies signed notices and cannot wrap room keys."
