#!/bin/bash
# Coverage-guided fuzzing of std2 against std: builds each differential
# driver in test/fuzz with libFuzzer, AddressSanitizer and UBSan, and runs it
# for a fixed time. The lit tests run the same drivers on a fixed set of
# pseudo-random inputs; this goes deeper and is meant to be run for minutes
# or hours after std2 changes.
#
# Usage: fuzz-std2.sh [seconds per driver, default 60] [driver ...]
#   drivers default to every test/fuzz/*.cpp (vector, string, deque, maps).
# Output, under build/fuzz: <driver> (the binary), <driver>-corpus/ (inputs
# kept between runs, so later runs start from what earlier ones reached),
# <driver>.log, and <driver>-crash-* for any input that failed.
# Needs the libFuzzer runtime (COMPILER_RT_BUILD_LIBFUZZER=ON).
# The project root, two directories above this script.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CLANG=${SAFECXX:-$ROOT/build/llvm-clang/bin/clang}
OUT=$ROOT/build/fuzz
SECONDS_EACH=${1:-60}
shift
drivers=("$@")
if [ ${#drivers[@]} -eq 0 ]; then
  for f in "$ROOT"/test/fuzz/*.cpp; do drivers+=("$(basename "$f" .cpp)"); done
fi

mkdir -p "$OUT"
failed=0
for d in "${drivers[@]}"; do
  if ! "$CLANG" -std=c++20 -g -O1 -DFUZZ_LIBFUZZER \
      -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined \
      "$ROOT/test/fuzz/$d.cpp" -lstdc++ -o "$OUT/$d"; then
    echo "$d: BUILD FAILED"
    failed=1
    continue
  fi
  mkdir -p "$OUT/$d-corpus"
  if nice -n 19 "$OUT/$d" -max_total_time="$SECONDS_EACH" -max_len=4096 \
      -artifact_prefix="$OUT/$d-" -print_final_stats=1 "$OUT/$d-corpus" \
      > "$OUT/$d.log" 2>&1; then
    runs=$(grep -o 'number_of_executed_units: *[0-9]*' "$OUT/$d.log" | grep -o '[0-9]*$')
    echo "$d: ok, $runs runs in ${SECONDS_EACH}s"
  else
    echo "$d: FAILED, see $OUT/$d.log"
    grep -m3 -E 'FUZZ_CHECK failed|ERROR: AddressSanitizer|runtime error|Test unit written' "$OUT/$d.log"
    failed=1
  fi
done
exit $failed
