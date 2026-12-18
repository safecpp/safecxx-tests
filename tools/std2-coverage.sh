#!/bin/bash
# Measures how much of std2.h the tests execute, with the compiler's
# source-based coverage. Builds each test program with coverage
# instrumentation, runs it, merges the profiles and reports per function
# (test/tools/std2-coverage-report.py).
#
# Usage: std2-coverage.sh [--lines] [test.cpp ...]
#   The default tests are test/std2/unit/*.pass.cpp. --lines also lists every
#   executable line that no test reached.
# Output under build/cov (or $COV_OUT): bin/ (instrumented programs), prof/ (raw profiles),
# std2.profdata, std2.lcov. Programs that take arguments are run without any.
# Needs the profile runtime (COMPILER_RT_BUILD_PROFILE=ON) and the llvm-cov
# and llvm-profdata tools in the compiler's bin directory.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CLANG=${SAFECXX:-$ROOT/build/llvm-clang/bin/clang}
BIN="$(dirname "$CLANG")"
OUT=${COV_OUT:-$ROOT/build/cov}
# A test that is expected to panic aborts; no core file is wanted.
ulimit -c 0
report_args=()
tests=()
for arg in "$@"; do
  if [ "$arg" = "--lines" ]; then report_args+=("--lines"); else tests+=("$arg"); fi
done
[ ${#tests[@]} -eq 0 ] && tests=("$ROOT"/test/std2/unit/*.pass.cpp)

rm -rf "$OUT/bin" "$OUT/prof"
mkdir -p "$OUT/bin" "$OUT/prof"
objects=()
failed=0
for t in "${tests[@]}"; do
  name="$(basename "$t" .cpp)"
  if ! "$CLANG" -std=c++20 -fprofile-instr-generate -fcoverage-mapping \
      -mllvm -system-headers-coverage "$t" -lstdc++ -lpthread \
      -o "$OUT/bin/$name" 2> "$OUT/bin/$name.log"; then
    echo "$name: BUILD FAILED, see $OUT/bin/$name.log"
    failed=1
    continue
  fi
  if ! LLVM_PROFILE_FILE="$OUT/prof/$name.profraw" "$OUT/bin/$name" \
      > /dev/null 2> "$OUT/bin/$name.err"; then
    echo "$name: exited with an error, see $OUT/bin/$name.err"
    failed=1
  fi
  [ ${#objects[@]} -eq 0 ] && objects+=("$OUT/bin/$name") || objects+=("-object" "$OUT/bin/$name")
done
[ ${#objects[@]} -eq 0 ] && exit 1

"$BIN/llvm-profdata" merge -o "$OUT/std2.profdata" "$OUT"/prof/*.profraw || exit 1
"$BIN/llvm-cov" export "${objects[@]}" -instr-profile="$OUT/std2.profdata" \
  -format=lcov > "$OUT/std2.lcov" 2> "$OUT/llvm-cov.err" || exit 1
python3 -I "$ROOT/test/tools/std2-coverage-report.py" "$OUT/std2.lcov" "${report_args[@]}"
exit $failed
