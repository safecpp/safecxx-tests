#!/bin/bash
# Sweep: run the Safe C++ checks over Clang's C++ tests with the feature on.
# Usage: [CLANG=path] [SWEEP_FLAGS='-flag ...'] legacy-sweep.sh OUTDIR
# CLANG defaults to build/llvm-clang; SWEEP_FLAGS are extra -cc1 flags, where
# @OUT@ stands for the file's own output prefix (OUTDIR/src/NAME).
# Compare OUTDIR/src/*.err against a previous run's, normalizing the OUTDIR
# paths that appear inside messages; only the two known crashes
# (reference-in-blocks.cpp, friend2.cpp) differ run to run.
# The project root, two directories above this script.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CLANG=$(realpath "${CLANG:-$ROOT/build/llvm-clang/bin/clang}")
OUT=$1
mkdir -p "$OUT/src"
for d in CodeGenCXX SemaCXX SemaTemplate; do
  for f in $ROOT/llvm-project/clang/test/$d/*.cpp; do
    n=$d-$(basename "$f")
    { echo '#feature on safety'; cat "$f"; } > "$OUT/src/$n"
  done
done
run() {
  f=$1
  s=$(date +%s.%N)
  timeout 60 nice -n 19 ionice -c3 "$CLANG" -cc1 -std=c++20 -fsyntax-only -fcxx-exceptions -fexceptions -w \
    -triple x86_64-linux-gnu ${SWEEP_FLAGS//@OUT@/$f} "$f" > /dev/null 2> "$f.err"
  rc=$?
  e=$(date +%s.%N)
  printf '%s %d %.2f\n' "$(basename "$f")" "$rc" "$(echo "$e - $s" | bc)"
}
export -f run
export CLANG SWEEP_FLAGS
ls "$OUT"/src/*.cpp | xargs -P16 -I{} bash -c 'run {}' > "$OUT/results.txt"
echo "crashes (rc>1, not 124):"
awk '$2>1 && $2!=124' "$OUT/results.txt"
echo "timeouts:"
awk '$2==124' "$OUT/results.txt"
echo "slowest:"
sort -k3 -n -r "$OUT/results.txt" | head -5
