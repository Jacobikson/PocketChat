#!/usr/bin/env bash
# Build and run the text-layer test. Needs g++ and nothing else.
set -euo pipefail
cd "$(dirname "$0")/.."
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
g++ -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter -I src -o "$WORK/test" tools/test_glyphs.cpp
"$WORK/test"
