#!/bin/bash
# Build the Safe C++ clang with the resource limits this machine needs:
# 16 jobs, lowest CPU priority and idle I/O priority. The default ninja job
# count (34 on 32 cores) exhausts memory and hangs the machine.
# Usage: [BUILD_DIR=dir] build-clang.sh [ninja targets]
# The default targets are clang, diagtool, clangd, clang-tidy and
# clang-format: the Clang
# Misc tests run diagtool, which reads the diagnostic tables and fails when
# they are stale; clangd and clang-tidy are the migration tools, clang-format
# formats dialect code, and the Safe C++ suite's tools/ tests run them.
# BUILD_DIR defaults to build/llvm-clang under the project root (clang-hosted,
# shared libraries, mold). build/llvm is the older GCC-hosted static build.
# The AddressSanitizer runtime (LLVM_ENABLE_RUNTIMES=compiler-rt, asan only)
# is a separate CMake sub-build whose ninja ignores -j16; build it with
#   build-clang.sh runtimes-configure
#   nice -n 19 ionice -c3 ninja -j16 -C build/llvm-clang/runtimes/runtimes-bins
# The project root, two directories above this script.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR=${BUILD_DIR:-$ROOT/build/llvm-clang}
targets=("$@")
[ ${#targets[@]} -eq 0 ] && targets=(clang diagtool clangd clang-tidy clang-format)

# Stop the build when the machine has less than MIN_FREE_GB of memory left:
# running out freezes the desktop. A stopped build goes on where it was when
# this script is run again. exec below keeps this shell's process id, so $$ is
# ninja while the guard runs.
MIN_FREE_GB=${MIN_FREE_GB:-6}
(
  while kill -0 $$ 2>/dev/null; do
    free_kb=$(awk '/^MemAvailable:/ { print $2 }' /proc/meminfo)
    if [ "$free_kb" -lt $((MIN_FREE_GB * 1024 * 1024)) ]; then
      echo "build-clang.sh: under ${MIN_FREE_GB} GB of memory left, stopping the build" >&2
      kill -TERM $$
      exit
    fi
    sleep 1
  done
) > /dev/null &
exec nice -n 19 ionice -c3 ninja -j16 -C "$BUILD_DIR" "${targets[@]}"
