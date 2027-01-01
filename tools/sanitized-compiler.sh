#!/bin/bash
# Builds the compiler itself with AddressSanitizer and
# UndefinedBehaviorSanitizer, and runs tests with that build, to find faults
# of the compiler that a test's result doesn't show: a read of freed or
# uninitialized memory, a null reference, an overflow in the compiler's own
# arithmetic.
# Usage: sanitized-compiler.sh build            configure and build (long)
#        sanitized-compiler.sh test [PATH...]   run tests with it; by default
#                                               the tests of constant expressions
# It needs the project layout: the fork in llvm-project/. The build is in
# build/llvm-asan, beside the ordinary one, and takes about 20 GB. Test
# results are in build/suite-asan.txt. A test that makes the sanitizers
# report fails, with the report in its output.
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
B="$ROOT/build/llvm-asan"
case "${1:-}" in
build)
  cmake -G Ninja -S "$ROOT/llvm-project/llvm" -B "$B" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="${CC:-/usr/bin/clang}" \
    -DCMAKE_CXX_COMPILER="${CXX:-/usr/bin/clang++}" \
    -DLLVM_USE_LINKER=mold \
    -DLLVM_ENABLE_PROJECTS=clang \
    -DLLVM_TARGETS_TO_BUILD=X86 \
    -DLLVM_ENABLE_ASSERTIONS=ON \
    -DLLVM_USE_SANITIZER="Address;Undefined" \
    -DLLVM_OPTIMIZED_TABLEGEN=ON \
    -DLLVM_PARALLEL_LINK_JOBS=2 \
    -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF \
    -DLLVM_INCLUDE_DOCS=OFF -DCLANG_INCLUDE_DOCS=OFF \
    -DCLANG_ENABLE_STATIC_ANALYZER=OFF > "$B.configure.log" 2>&1 || {
      tail -20 "$B.configure.log"; exit 1; }
  BUILD_DIR="$B" bash "$ROOT/test/tools/build-clang.sh" clang FileCheck split-file
  ;;
test)
  shift
  T="$ROOT/test"
  [ $# -eq 0 ] && set -- "$T/array/slice-constexpr.cpp" \
    "$T/array/slice-constexpr-run.cpp" "$T/array/slice-constexpr-pch.cpp" \
    "$T/choice/match-constexpr.cpp" "$T/choice/match-constexpr-jumps.cpp" \
    "$T/std2/constexpr.cpp" "$T/std2/constexpr-panics.cpp" \
    "$T/std2/constexpr-tables.cpp" "$T/std2/unit" "$T/recovery" "$T/choice"
  # The machine's usual GCC, as the ordinary build's clang.cfg names it.
  for cfg in clang.cfg clang++.cfg; do
    [ -e "$B/bin/$cfg" ] || cp "$ROOT/build/llvm-clang/bin/$cfg" "$B/bin/" 2>/dev/null
  done
  # Leaks of the compiler at exit are not what is looked for.
  export ASAN_OPTIONS=detect_leaks=0:abort_on_error=0
  export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
  nice -n 19 lit -v -j8 --param safecxx="$B/bin/clang" \
    --param filecheck="$B/bin/FileCheck" --param output="$ROOT/build/test-asan" \
    "$@" > "$ROOT/build/suite-asan.txt" 2>&1
  tail -5 "$ROOT/build/suite-asan.txt"
  grep -E "^(FAIL|UNRESOLVED)" "$ROOT/build/suite-asan.txt" | head -20
  echo "sanitizer reports: $(grep -cE 'ERROR: AddressSanitizer|runtime error:' "$ROOT/build/suite-asan.txt")"
  ;;
*)
  sed -n '2,16p' "${BASH_SOURCE[0]}"; exit 2 ;;
esac
