#!/bin/bash
# The full check before a release: the suite with both standard libraries,
# the std2 tests with the std2 module and each library, Clang's own suites,
# the ported libraries and the playground, all at once.
# Usage: full-check.sh
# It needs the project layout: the fork built in build/llvm-clang, libc++ in
# build/libcxx (build-libcxx.sh), the ported libraries in apps/ with their
# baselines (port-check.sh), and the website with its playground built. The
# results are in build/: suite.txt, suite-libcxx.txt, suite-module.txt,
# suite-module-libcxx.txt, clang-suite.txt, port-check/round.txt and
# playground/*.txt. It prints the failures of each at the end.
cd "$(dirname "$0")/../.."; BB=$PWD/build/llvm-clang/bin; T=build/llvm-clang/tools/clang/test
L="nice -n 19 lit -v -j9 --param safecxx=$BB/clang --param filecheck=$BB/FileCheck"
$L test > build/suite.txt 2>&1 &
$L --param stdlib=libc++ test > build/suite-libcxx.txt 2>&1 &
S=$(grep -rlE '#include <std2(\.h|/)' test --include=*.cpp | grep -v Inputs)
($L --param std2=module $S > build/suite-module.txt 2>&1; $L --param std2=module --param stdlib=libc++ $S > build/suite-module-libcxx.txt 2>&1) &
nice -n 19 $BB/llvm-lit -s -j10 $T/{Parser,Preprocessor,Lexer,SemaCXX,AST,PCH,CodeGenCXX,SemaTemplate,Analysis,APINotes,Driver,Modules,CXX} > build/clang-suite.txt 2>&1 &
mkdir -p build/port-check build/playground
(for l in json11 tinyxml2 snappy double-conversion; do nice -n 19 bash test/tools/port-check.sh $l; done > build/port-check/round.txt 2>&1) &
# The playground needs only its own build, so it is checked meanwhile.
(cd website
node playground/tests/docs.mjs > ../build/playground/docs.txt &
node playground/tests/examples.mjs > ../build/playground/examples.txt &
nice -n 19 node playground/tests/compare.mjs --jobs 8 > ../build/playground/compare.txt &
npm run -s verify > ../build/playground/verify.txt 2>&1; echo "site verify rc=$?"; wait) &
wait
for f in suite suite-libcxx suite-module suite-module-libcxx clang-suite; do echo "== $f"; grep -E "^FAIL|Passed  |Failed  |Unsupported  " build/$f.txt; done
echo "== ports"; grep -c ": ok" build/port-check/round.txt; grep -E "mismatches [1-9]|differences [1-9]|FAIL" build/port-check/round.txt
for f in docs examples compare; do echo "== $f"; grep -E "^(different|crashed|FAILED)" build/playground/$f.txt | head; tail -1 build/playground/$f.txt; done
