#!/bin/bash
# Builds Boost.URL's unit-test program from a source tree with the Safe C++
# compiler and runs it.
# Usage: build-tests.sh SRC_DIR OUT_DIR [test-program arguments]
# SRC_DIR is a checkout of boostorg/url; the rest of Boost comes from the
# release unpacked under apps/boost. Objects are kept in OUT_DIR and only
# sources newer than their object are compiled again (headers are not
# tracked: remove OUT_DIR after changing one).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
SRC="$(cd "$1" && pwd)"; OUT="$2"; shift 2
CXX="${CXX:-$ROOT/build/llvm-clang/bin/clang++}"
BOOST="${BOOST_ROOT:-$ROOT/apps/boost/boost_1_93_0}"
FLAGS="-std=c++20 -O1 -g0 -w -DBOOST_URL_NO_LIB -DBOOST_URL_SOURCE -DBOOST_URL_STATIC_LINK
  -I$SRC/include -I$SRC/test/unit -I$SRC/extra/test_suite -I$SRC/example/router -I$BOOST"
mkdir -p "$OUT/obj"
OUT="$(cd "$OUT" && pwd)"
cd "$SRC"
# The router example's two library files, as the tests' CMakeLists.txt takes
# them. snippets.cpp is left out: it needs Boost.Filesystem built.
{ find src test/unit extra/test_suite -name '*.cpp' | grep -v '^test/unit/snippets.cpp$'
  echo example/router/impl/matches.cpp; echo example/router/detail/impl/router.cpp; } |
  sort > "$OUT/sources.txt"
rm -f "$OUT"/obj/example_router_router.cpp.o* "$OUT"/obj/test_unit_snippets.cpp.o*
compile() {
  obj="$OUT/obj/$(echo "$1" | tr '/' '_').o"
  if [ ! -e "$obj" ] || [ "$1" -nt "$obj" ]; then
    nice -n 19 "$CXX" $FLAGS -c "$1" -o "$obj" 2> "$obj.err" || { echo "FAILED: $1"; head -20 "$obj.err"; return 1; }
  fi
}
export -f compile; export OUT CXX FLAGS
xargs -a "$OUT/sources.txt" -P 16 -I{} bash -c 'compile {}' > "$OUT/compile.log" 2>&1
if grep -q "^FAILED" "$OUT/compile.log"; then
  grep -c "^FAILED" "$OUT/compile.log"; head -60 "$OUT/compile.log"; exit 1
fi
"$CXX" -o "$OUT/tests" "$OUT"/obj/*.o -lstdc++ -lm -lpthread > "$OUT/link.log" 2>&1 || { head -30 "$OUT/link.log"; exit 1; }
"$OUT/tests" "$@" > "$OUT/tests.txt" 2>&1
status=$?
tail -5 "$OUT/tests.txt"
exit $status
