#!/bin/bash
# Build libc++, libc++abi and libunwind from the fork's own sources with the
# fork's compiler, for running the tests against libc++:
#   lit --param stdlib=libc++ test/std2
# Usage: build-libcxx.sh
# The result is in build/libcxx (include/ and lib/). Nothing is installed
# outside it. JOBS (default 8) limits the parallel jobs.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BIN=$ROOT/build/llvm-clang/bin
BUILD=$ROOT/build/libcxx
if [ ! -f "$BUILD/build.ninja" ]; then
  # One include and one lib directory, without a per-target level.
  cmake -G Ninja -S "$ROOT/llvm-project/runtimes" -B "$BUILD" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER="$BIN/clang" -DCMAKE_CXX_COMPILER="$BIN/clang++" \
    -DLLVM_ENABLE_RUNTIMES="libcxx;libcxxabi;libunwind" \
    -DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF \
    -DLLVM_INCLUDE_TESTS=OFF -DLIBCXX_INCLUDE_TESTS=OFF -DLIBCXXABI_INCLUDE_TESTS=OFF \
    -DLIBUNWIND_INCLUDE_TESTS=OFF -DLIBCXX_INCLUDE_BENCHMARKS=OFF
fi
# libc++'s generators import a module from their own directory, which Python
# leaves out of its path when PYTHONSAFEPATH is set.
export PYTHONPATH=$ROOT/llvm-project/libcxx/utils
exec nice -n 19 ionice -c3 ninja -j"${JOBS:-8}" -C "$BUILD" cxx cxxabi unwind
