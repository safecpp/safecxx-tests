#!/bin/bash
# Builds difftest.cpp against the original Boost.URL and against the port,
# runs both with the same inputs and compares what they print.
# Usage: difftest.sh ORIG_SRC PORT_SRC ORIG_OUT PORT_OUT [COUNT [SEED]]
# ORIG_SRC is a checkout of the original (tag boost-1.93.0) and PORT_SRC
# one of the port; ORIG_OUT and PORT_OUT are the directories build-tests.sh
# built the two in.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
CXX="${CXX:-$ROOT/build/llvm-clang/bin/clang++}"
ORIG_SRC="$(cd "$1" && pwd)"; PORT_SRC="$(cd "$2" && pwd)"
ORIG="$(cd "$3" && pwd)"; PORT="$(cd "$4" && pwd)"
COUNT="${5:-200000}"; SEED="${6:-1}"
build() { # source tree, build directory
  "$CXX" -std=c++20 -O1 -w -DBOOST_URL_NO_LIB -DBOOST_URL_STATIC_LINK \
    -I"$1/include" -I"${BOOST_ROOT:-$ROOT/apps/boost/boost_1_93_0}" \
    "$HERE/difftest.cpp" "$2"/obj/src_*.o -o "$2/difftest" -lstdc++ -lm || exit 1
}
build "$ORIG_SRC" "$ORIG"
build "$PORT_SRC" "$PORT"
"$ORIG/difftest" "$COUNT" "$SEED" > "$ORIG/difftest.txt"; echo "original: exit $?"
"$PORT/difftest" "$COUNT" "$SEED" > "$PORT/difftest.txt"; echo "port: exit $?"
wc -l < "$ORIG/difftest.txt"
if cmp -s "$ORIG/difftest.txt" "$PORT/difftest.txt"; then
  echo "same output"
else
  echo "DIFFERENT"; diff "$ORIG/difftest.txt" "$PORT/difftest.txt" | head -6 | cut -c1-600
fi
