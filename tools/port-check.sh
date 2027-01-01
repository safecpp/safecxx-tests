#!/bin/bash
# Rebuilds one ported library with the current compiler and its shipped std2,
# plain and under ASan, and compares it with the recorded baselines.
# Usage: port-check.sh json11|snappy|double-conversion|tinyxml2
# It needs the project layout: the compiler in build/llvm-clang, the port's
# checkout in apps/<library> (or $SRCROOT/<library>), and in build/<library>
# the baselines recorded when the port was made: the original's test output
# and the comparison drivers. Everything is written under
# build/port-check/<library>-final.
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
CXX=$R/build/llvm-clang/bin/clang++
CC=$R/build/llvm-clang/bin/clang
LIB=$1
A=${SRCROOT:-$R/apps}/$LIB
B=$R/build/$LIB
W=$R/build/port-check/$LIB-final
E=$R/build/port-check/empty
mkdir -p "$W" "$E"
cd "$W" || exit 1

step() { # step NAME LOG COMMAND...: runs the command and prints ok or FAILED
  local name=$1 log=$2; shift 2
  if "$@" > "$log" 2>&1; then echo "$LIB: ok      $name"
  else echo "$LIB: FAILED  $name (status $?, $W/$log)"; return 1; fi
}

same() { # same NAME OLD NEW: compares outputs with the timings removed
  local f='/milli-seconds/d; s/ ([0-9]* ms[^)]*)//; s/[[:space:]]*$//; /^$/d'
  if diff <(sed "$f" "$2") <(sed "$f" "$3") > "$1.diff"; then
    echo "$LIB: ok      $1 output identical"
  else echo "$LIB: DIFFERS $1 ($W/$1.diff, $(grep -c '^[<>]' "$1.diff") lines)"; fi
}

SAN="-fsanitize=address -fno-omit-frame-pointer"

case $LIB in
json11)
  F="-std=c++20 -O -Wno-unqualified-std-cast-call -fno-rtti -fno-exceptions"
  SRC="$A/json11.cpp $A/core.cpp $A/test.cpp"
  step build build.log $CXX $F $SRC -o test-new &
  step build-asan build-asan.log $CXX $F $SAN $SRC -o test-asan &
  wait
  for v in new asan; do (
    step test-$v run-$v.txt ./test-$v && same test-$v "$B/core.txt" run-$v.txt
    step difftest-$v diff-$v.txt python3 "$B/difftest.py" "$B/test-step1b" ./test-$v
    tail -1 diff-$v.txt ) &
  done; wait ;;
snappy)
  for v in new asan; do (
    S=; [ $v = asan ] && S=$SAN
    step cmake-$v cmake-$v.log cmake -G Ninja -S "$A" -B $v \
      -DCMAKE_CXX_COMPILER=$CXX -DCMAKE_C_COMPILER=$CC -DCMAKE_BUILD_TYPE=RelWithDebInfo \
      -DCMAKE_CXX_STANDARD=20 "-DCMAKE_CXX_FLAGS=-Wno-error=character-conversion $S" \
      -DSNAPPY_BUILD_BENCHMARKS=OFF &&
    step build-$v build-$v.log cmake --build $v -j2 || exit
    step unittest-$v run-$v.txt env -C "$A" "$W/$v/snappy_unittest" &&
      same unittest-$v "$B/step1b.cmp" run-$v.txt
    step driver-$v driver-$v.log $CXX -std=c++20 -O2 $S -I "$A" -I $v \
      "$B/difftest/driver.cc" $v/libsnappy.a -o driver-$v || exit
    [ $v = new ] && step old-driver old.log "$B/difftest/driver-old" out-old.txt "$A"/testdata/*
    step difftest-$v diff-$v.log ./driver-$v out-$v.txt "$A"/testdata/* ) &
  done; wait
  for v in new asan; do same out-$v out-old.txt out-$v.txt; done
  wc -l out-old.txt ;;
double-conversion)
  for v in new asan; do (
    S=; [ $v = asan ] && S=$SAN
    mkdir -p obj-$v
    if printf '%s\n' "$A"/double-conversion/*.cc "$A"/test/cctest/*.cc |
      xargs -P2 -I{} sh -c "$CXX -std=c++20 -O2 $S -I $A -c {} -o obj-$v/\$(basename {} .cc).o" \
      > build-$v.log 2>&1
    then echo "$LIB: ok      build-$v"; else echo "$LIB: FAILED  build-$v ($W/build-$v.log)"; exit; fi
    step link-$v link-$v.log $CXX $S obj-$v/*.o -o cctest-$v || exit
    step cctest-$v run-$v.txt ./cctest-$v
    same cctest-$v "$B/baseline.txt" run-$v.txt ) &
  done; wait ;;
tinyxml2)
  for v in new asan; do (
    S=; [ $v = asan ] && S=$SAN
    step cmake-$v cmake-$v.log cmake -G Ninja -S "$A" -B $v \
      -DCMAKE_CXX_COMPILER=$CXX -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_CXX_STANDARD=20 \
      "-DCMAKE_CXX_FLAGS=$S" &&
    step build-$v build-$v.log cmake --build $v -j2 || exit
    # xmltest writes into resources/out, so it runs on a copy.
    mkdir -p run-$v && cp -r "$A/resources" run-$v/
    step xmltest-$v run-$v.txt env -C run-$v "$W/$v/xmltest" &&
      same xmltest-$v "$B/step1b.cmp" run-$v.txt
    step driver-$v driver-$v.log $CXX -std=c++20 -O2 $S -I "$R/build/port-check/src/step1a" -I "$A" \
      "$B/difftest/driver.cpp" "$R/build/port-check/src/step1a/tinyxml2.cpp" "$A/tinyxml2-core.cpp" \
      -o driver-$v || exit
    step difftest-$v diff-$v.txt ./driver-$v "$A"/resources/*.xml
    tail -1 diff-$v.txt ) &
  done; wait ;;
esac
echo "$LIB: warnings by kind (plain build):"
cat build.log build-new.log driver-new.log 2>/dev/null | grep -oE "\[-W[^]]*\]" | sort | uniq -c
echo "$LIB: done in ${SECONDS}s"
