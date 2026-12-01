#!/usr/bin/env bash
# Host-side tests for the parts that compile cleanly and still break on screen:
# the text layer, and the keyboard-driver choice. Needs g++ and nothing else.
set -euo pipefail
cd "$(dirname "$0")/.."
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT

g++ -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter -I src -o "$WORK/test_glyphs" tools/test_glyphs.cpp
"$WORK/test_glyphs"

g++ -std=c++17 -O1 -Wall -Wextra -o "$WORK/test_keyboard" tools/test_keyboard_choice.cpp
"$WORK/test_keyboard"
