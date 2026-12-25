#!/usr/bin/env sh
# Build and run the platform-independent unit tests from the repository root.
set -eu

CXX=${CXX:-g++}
TMPDIR=${TMPDIR:-/tmp}
OUT="$TMPDIR/crosstown_test_core_math"

"$CXX" -std=c++17 -O2 tests/test_core_math.cpp -o "$OUT"
"$OUT"
