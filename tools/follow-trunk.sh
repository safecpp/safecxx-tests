#!/bin/bash
# Merge LLVM's newest trunk into the fork, build the result and test it.
# Usage: follow-trunk.sh [REF]      REF is a branch or tag of llvm-project,
#                                   main by default; a release tag such as
#                                   llvmorg-24.1.0 makes a release build
#        follow-trunk.sh --install-timer [HH:MM]
#                                   run it every night (default 03:00) as a
#                                   systemd user timer
#        follow-trunk.sh --remove-timer
#
# It works in its own checkout and build directory under build/trunk, so work
# in progress in llvm-project/ is neither used nor changed: what is merged is
# the last commit of branch safecxx. When everything passes, branch `nightly`
# (or `release-REF`) is set to the merge. Branch safecxx is never moved, and
# nothing is pushed. To take a nightly into the working branch:
#   git -C llvm-project merge --ff-only nightly
#
# Exit status: 0 passed or nothing new, 1 setup or build failure, 2 merge
# conflicts, 3 test failures. The report is build/trunk/reports/DATE-REF.md.
#
# The tests use the standard library of the system's GCC. The libc++ runs, the
# ported libraries and the playground are left to the full check.
set -uo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
REPO=$ROOT/llvm-project
WORK=$ROOT/build/trunk
SRC=$WORK/llvm-project
BUILD=$WORK/build
UNITS=${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user
# Tests that fail on this machine without our changes too.
KNOWN_FAILURES="Clang :: Driver/env.c"

case ${1:-} in
--install-timer)
  mkdir -p "$UNITS"
  # The memory limit covers the build and the tests together: past it the
  # kernel stops one of their processes instead of the desktop.
  cat > "$UNITS/safecxx-nightly.service" <<EOF
[Unit]
Description=Merge LLVM trunk into Safe C++, build and test

[Service]
Type=oneshot
ExecStart=/bin/bash $ROOT/test/tools/follow-trunk.sh
Nice=19
IOSchedulingClass=idle
MemoryMax=28G
MemorySwapMax=0
OOMPolicy=continue
EOF
  cat > "$UNITS/safecxx-nightly.timer" <<EOF
[Unit]
Description=Nightly Safe C++ build on LLVM trunk

[Timer]
OnCalendar=*-*-* ${2:-03:00}:00

[Install]
WantedBy=timers.target
EOF
  systemctl --user daemon-reload &&
    systemctl --user enable --now safecxx-nightly.timer &&
    systemctl --user list-timers safecxx-nightly.timer --no-pager
  exit ;;
--remove-timer)
  systemctl --user disable --now safecxx-nightly.timer
  rm -f "$UNITS/safecxx-nightly.service" "$UNITS/safecxx-nightly.timer"
  systemctl --user daemon-reload
  exit ;;
-*) sed -n '2,/^set /{/^set /d;s/^# \{0,1\}//;p}' "$0"; exit 1 ;;
esac

REF=${1:-main}
NAME=${REF//\//-}
if [ "$REF" = main ]; then BRANCH=nightly; else BRANCH=release-$NAME; fi
mkdir -p "$WORK/reports" "$WORK/logs"
REPORT=$WORK/reports/$(date +%F)-$NAME.md
exec 9> "$WORK/lock"
flock -n 9 || { echo "another run is in progress"; exit 1; }

say() { echo "$*" | tee -a "$REPORT"; }
finish() { # finish STATUS MESSAGE
  say ""; say "Result: $2"
  command -v notify-send > /dev/null &&
    notify-send "Safe C++ on LLVM $REF" "$2" 2> /dev/null
  exit "$1"
}
g() { git -C "$SRC" "$@"; }

: > "$REPORT"
say "# Safe C++ on LLVM $REF, $(date '+%F %H:%M')"
say ""

# 1. Fetch, and stop if there is nothing new.
git -C "$REPO" fetch --quiet --no-tags origin "$REF" 2> "$WORK/logs/fetch.txt" ||
  finish 1 "could not fetch $REF (build/trunk/logs/fetch.txt)"
TARGET=$(git -C "$REPO" rev-parse 'FETCH_HEAD^{commit}')
OURS=$(git -C "$REPO" rev-parse safecxx)
say "LLVM: $(git -C "$REPO" log -1 --format='%h, %cs, %s' "$TARGET")"
say "Ours: $(git -C "$REPO" log -1 --format='%h, %cs, %s' "$OURS")"
git -C "$REPO" merge-base --is-ancestor "$TARGET" "$OURS" &&
  finish 0 "nothing new, safecxx already contains it"
# The same two commits have been merged and have passed.
DONE=$(git -C "$REPO" rev-parse -q --verify "refs/heads/$BRANCH^@" | tr '\n' ' ')
[ "$DONE" = "$OURS $TARGET " ] &&
  finish 0 "nothing new, $BRANCH is already this merge"

# 2. Merge. The checkout belongs to this script, so leftovers of an
#    interrupted run are discarded.
if [ ! -e "$SRC/.git" ]; then
  git -C "$REPO" worktree prune
  git -C "$REPO" worktree add --quiet --detach "$SRC" "$OURS" \
    2> "$WORK/logs/worktree.txt" ||
    finish 1 "could not create the checkout (build/trunk/logs/worktree.txt)"
fi
g merge --abort 2> /dev/null
g checkout --quiet --force --detach "$OURS" ||
  finish 1 "could not check out safecxx in build/trunk"
if ! g merge --no-ff -m "Merge LLVM $REF $(g rev-parse --short "$TARGET")" \
     "$TARGET" > "$WORK/logs/merge.txt" 2>&1; then
  if [ -z "$(g diff --name-only --diff-filter=U)" ]; then
    finish 1 "the merge failed (build/trunk/logs/merge.txt)"
  fi
  g diff --diff-filter=U > "$WORK/logs/conflicts.diff"
  BASE=$(g merge-base "$OURS" "$TARGET")
  say ""; say "Files with conflicts, and LLVM's commits that touched them:"
  g diff --name-only --diff-filter=U | while read -r f; do
    say "- $f"
    g log --format='    - %h %s' "$BASE..$TARGET" -- "$f" | head -8 |
      while IFS= read -r l; do say "$l"; done
  done
  n=$(g diff --name-only --diff-filter=U | wc -l)
  g merge --abort
  finish 2 "conflicts in $n files, see build/trunk/logs/conflicts.diff"
fi
MERGE=$(g rev-parse HEAD)

# 3. Build, with the options of build/llvm-clang.
if [ ! -f "$BUILD/build.ninja" ]; then
  cmake -G Ninja -S "$SRC/llvm" -B "$BUILD" \
    -DCMAKE_BUILD_TYPE=Release -DLLVM_ENABLE_ASSERTIONS=ON \
    -DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_CXX_COMPILER=/usr/bin/clang++ \
    -DLLVM_ENABLE_PROJECTS="clang;clang-tools-extra" \
    -DLLVM_ENABLE_RUNTIMES=compiler-rt -DLLVM_TARGETS_TO_BUILD=X86 \
    -DBUILD_SHARED_LIBS=ON -DLLVM_USE_LINKER=mold -DLLVM_CCACHE_BUILD=ON \
    -DCOMPILER_RT_SANITIZERS_TO_BUILD="asan;tsan" \
    -DCOMPILER_RT_BUILD_LIBFUZZER=ON -DCOMPILER_RT_BUILD_PROFILE=ON \
    -DCOMPILER_RT_BUILD_BUILTINS=OFF -DCOMPILER_RT_BUILD_CTX_PROFILE=OFF \
    -DCOMPILER_RT_BUILD_GWP_ASAN=OFF -DCOMPILER_RT_BUILD_MEMPROF=OFF \
    -DCOMPILER_RT_BUILD_ORC=OFF -DCOMPILER_RT_BUILD_XRAY=OFF \
    -DCOMPILER_RT_DEFAULT_TARGET_ONLY=ON -DCOMPILER_RT_INCLUDE_TESTS=OFF \
    > "$WORK/logs/cmake.txt" 2>&1 ||
    finish 1 "CMake failed (build/trunk/logs/cmake.txt)"
  # The GCC install to use; without it no standard header is found.
  cp "$ROOT"/build/llvm-clang/bin/{clang,clang++}.cfg "$BUILD/bin/" ||
    finish 1 "could not copy clang.cfg"
fi
START=$SECONDS
BUILD_DIR=$BUILD bash "$ROOT/test/tools/build-clang.sh" -k 0 \
  clang diagtool clangd clang-tidy clang-format clang-test-depends \
  clangd-indexer clangd-remap IndexBenchmark dexp CTTestTidyModule \
  ClangdFeatureModuleExample ClangdStandaloneTweakExample \
  runtimes-configure > "$WORK/logs/build.txt" 2>&1 &&
  BUILD_DIR=$BUILD/runtimes/runtimes-bins \
    bash "$ROOT/test/tools/build-clang.sh" all >> "$WORK/logs/build.txt" 2>&1
STATUS=$?
if [ $STATUS -ne 0 ]; then
  say ""; say "First build errors:"
  grep -E "error:|build-clang.sh:" "$WORK/logs/build.txt" | sort -u | head -20 |
    while IFS= read -r l; do say "    ${l//$WORK\//}"; done
  finish 1 "the merge has no conflicts but does not build (build/trunk/logs/build.txt)"
fi
say "Build: $(((SECONDS - START) / 60)) minutes"

# 4. Test: the Safe C++ suite and Clang's own, together 16 jobs.
START=$SECONDS
T=$BUILD/tools/clang/test
nice -n 19 lit -v -j6 --param "safecxx=$BUILD/bin/clang" \
  --param "filecheck=$BUILD/bin/FileCheck" "$ROOT/test" \
  > "$WORK/logs/suite.txt" 2>&1 &
nice -n 19 "$BUILD/bin/llvm-lit" -s -j10 \
  "$T"/{Parser,Preprocessor,Lexer,SemaCXX,AST,PCH,CodeGenCXX,SemaTemplate,Analysis,APINotes,Driver} \
  "$T"/{CodeGen,CodeGenCoroutines,OpenMP,Sema,Modules,DebugInfo,Index,FixIt,Misc,CXX,Frontend,Format} \
  "$BUILD"/tools/clang/tools/extra/{test/clang-tidy,clangd/test} \
  > "$WORK/logs/clang-suite.txt" 2>&1 &
wait
say "Tests: $(((SECONDS - START) / 60)) minutes"
FAILED=
for f in suite clang-suite; do
  say ""; say "$f:"
  grep -E "^ +(Passed|Failed|Unsupported|Unexpectedly Passed|Timed Out|Unresolved) *:" \
    "$WORK/logs/$f.txt" | while IFS= read -r l; do say "$l"; done
  # A suite that did not get to its summary did not pass.
  grep -qE "^ +Passed *:" "$WORK/logs/$f.txt" || {
    say "  did not finish"; FAILED="$FAILED $f"; }
  BAD=$(grep -E "^(FAIL|XPASS|TIMEOUT|UNRESOLVED): " "$WORK/logs/$f.txt" |
    sed -E 's/^[A-Z]+: //; s/ \([0-9]+ of [0-9]+\)$//' | sort -u |
    grep -vxF "$KNOWN_FAILURES")
  if [ -n "$BAD" ]; then
    FAILED="$FAILED $f"
    while IFS= read -r l; do say "- $l"; done <<< "$BAD"
  fi
done
[ -n "$FAILED" ] && finish 3 "tests failed in:$FAILED"

# 5. Passed. safecxx may have moved on during the run; the branch still names
#    exactly what was tested.
git -C "$REPO" branch --force "$BRANCH" "$MERGE" ||
  finish 1 "passed, but branch $BRANCH could not be set"
finish 0 "passed, branch $BRANCH is $(g rev-parse --short "$MERGE")"
