# The tools behind the tests

Everything we run to check the compiler is here, so that it can be run
again by someone else. The `.cpp` and `.test` files in this directory are
ordinary tests of the compiler's companion tools (clang-tidy, clangd, the
migration scripts); the rest are the scripts described below.

Two kinds of script are here, and the tables say which is which:

- **Clone**: needs only this repository and a compiler, a release package
  or a build. Name the compiler as the script's usage says, usually
  `--clang` or `$SAFECXX`.
- **Project**: needs the compiler's sources and build beside this
  directory's parent, as the developers have them: the fork in
  `llvm-project/`, its build in `build/llvm-clang/`, and for some the ported
  libraries in `apps/`. These rebuild the compiler or read its sources.

`CLANG` below stands for the path of the compiler, `.../bin/clang++`.

## The regular run

```sh
lit -v --param safecxx=CLANG .            # from the top of this repository
```

The parameters that change how it runs are in the top-level README. The
ones that make a separate check of their own:

| Run | What it checks | Needs |
|---|---|---|
| `lit --param std=c++23 .`, `--param std=c++26` | The tests that name C++20, at a later standard | Clone |
| `lit --param std2=module .` | std2 through `import std2;` in place of the header | Clone |
| `lit --param stdlib=libc++ .` | The suite with libc++ in place of libstdc++ | Project: `build-libcxx.sh` first |
| `lit --param check=behaviour .` | What is accepted and refused, ignoring the wording of errors (`behaviour-compiler.py`) | Clone |
| `lit --param constexpr_trace=FILE .` | Records the functions that constant expressions ran; see below | Clone, compiler after 0.1.1 |

`full-check.sh` (Project) runs the suite with both standard libraries, the
std2 tests with the module, Clang's own suites, the ported libraries and
the playground together, and prints the failures of each.

## Constant expressions

What a `constexpr` function may do in Safe C++ is tested four ways.

**Both modes.** A std2 unit test calls its test functions from `main`, and
`ALSO_CONSTANT(test);` (`std2/unit/Inputs/check.h`) runs the same function
in a constant expression, where a failed `CHECK` is a compile error.
`constexpr-both-modes.py` (Clone) adds that line to every test function
that can run in one:

```sh
python3 tools/constexpr-both-modes.py --clang CLANG std2/unit/*.pass.cpp
```

The tests named `std2/unit/constant-*.pass.cpp` were written for it by
hand, over arrays, since most of the others hold their data in a vector.

**Coverage.** Which `constexpr` functions of std2 some constant expression
ran to the end (Clone):

```sh
lit --param constexpr_trace=$PWD/trace.txt --param safecxx=CLANG .
printf '#feature on safety\n#include <std2.h>\n' > tu.cpp
CLANG -std=c++20 -fsyntax-only -Xclang -ast-dump=json \
  -Xclang -ast-dump-filter=std2 tu.cpp > ast.json
python3 tools/constexpr-coverage.py ast.json \
  "$(CLANG -print-resource-dir)/include/std2/core.h" trace.txt --list
```

The trace and the dump must be of the same header. The script counts apart
the functions out of reach: those that need an object a constant expression
can't hold, such as a vector. `--list` gives the ones within reach that
nothing ran, `--list-out-of-reach` the others with the reason for each.

**Tables.** `gen-constexpr-tables.py` (Clone) writes
`std2/constexpr-tables.cpp`: cases for well-formed UTF-8, UTF-16 and UTF-32,
integer parsing, sorting and checked arithmetic, with each answer worked
out in Python. The test checks every case in a constant expression and
again when the program runs.

```sh
python3 tools/gen-constexpr-tables.py --seed 1 --count 150   # the file as committed
python3 tools/gen-constexpr-tables.py --seed 7 --count 400 -o /tmp/more.cpp
```

**Mutations.** `mutate-constexpr.py` (Project) breaks the constant
evaluator or std2 in one place at a time, builds the compiler and runs the
tests of constant expressions. A mutation the tests pass with is a check
they don't make. `--list` shows the mutations.

```sh
python3 tools/mutate-constexpr.py            # all of them, a build each
python3 tools/mutate-constexpr.py --only 1,7
```

**Against rustc.** `const-diff.py` (Clone, and `rustc`) writes random
programs as a Rust `const fn` and as a constexpr safe function, and compares
the constant each compiler works out, or that both refuse, and what the
compiled C++ gives when it runs. `const-diff.test` runs 80 of them.

```sh
python3 tools/const-diff.py --clang CLANG --count 3000 --seed 100
```

**The compiler under the sanitizers.** `sanitized-compiler.sh` (Project)
builds the compiler itself with AddressSanitizer and
UndefinedBehaviorSanitizer and runs tests with that build, which finds
faults of the compiler that a test's result doesn't show.

```sh
bash tools/sanitized-compiler.sh build      # a build of its own, about 20 GB
bash tools/sanitized-compiler.sh test       # the tests of constant expressions
bash tools/sanitized-compiler.sh test borrow lifetime
```

Give it the folder of the tests to run the whole suite, about 25 minutes:
`bash tools/sanitized-compiler.sh test $PWD`.

The other tests of constant expressions are ordinary ones:
`array/slice-constexpr*.cpp`, `choice/match-constexpr*.cpp`,
`std2/constexpr.cpp` and `std2/constexpr-panics.cpp`.

## The borrow checker against other checkers

| Script | What it does | Needs |
|---|---|---|
| `borrow-diff.py` | Writes random programs in Safe C++ and in Rust and compares what this compiler and rustc accept; `borrow-diff.test` runs a fixed set | Clone, and `rustc` |
| `run-diff.py` | Runs the generated programs this compiler accepts, under the sanitizers, to find one it should have refused; `run-diff.test` | Clone, and the sanitizer runtimes |
| `polonius-diff.py` | Gives the facts of every function the compiler borrow-checks to Polonius and compares the verdicts; `polonius-diff.test` | Clone, and the checker in `polonius-check/` built with cargo |

## std2

| Script | What it does | Needs |
|---|---|---|
| `fuzz-std2.sh` | Builds the drivers in `fuzz/`, which run a std2 container beside the `std` one on the same operations, with libFuzzer and the sanitizers, and runs each for a time | Project |
| `std2-coverage.sh`, `std2-coverage-report.py` | Which lines and functions of std2 the test programs execute when they run | Project |
| `std2-api-coverage.py` | The public std2 functions that no test calls by name | Project: reads std2 from the fork's sources |
| `std2-guide-signatures.py` | Whether the signatures of the std2 guide show `constexpr` and `[[nodiscard]]` where the headers have them; `--write` adds the missing ones | Project: reads `spec/std2-guide/` |
| `std2-module-clang.py` | Stands for the compiler in `lit --param std2=module` | Clone |
| `build-libcxx.sh` | Builds libc++ from the fork with the fork, for `--param stdlib=libc++` | Project |

## The compiler's messages and tools

| Script | What it does | Needs |
|---|---|---|
| `untested-diagnostics.py` | The Safe C++ error messages that no test produces, by comparing their wording with the tests' text | Project: reads the fork's `DiagnosticSafeCxxKinds.td`; `--td FILE` names another |
| `parser-fuzz.py` | Changes a few tokens of a test at a time and compiles the result, to find input that stops the compiler | Clone with `--clang`; best with a build that has assertions on |
| `format-check.py` | That clang-format keeps the meaning of dialect code: same tokens, same diagnostics, stable; `format/corpus.test` | Clone with `--clang` and `--clang-format` |
| `behaviour-compiler.py` | Stands for the compiler in `lit --param check=behaviour` | Clone |

## Ordinary C++ and the ported libraries

| Script | What it does | Needs |
|---|---|---|
| `legacy-sweep.sh`, `sweep-compare.py` | Compiles Clang's own C++ tests with the safety feature on, and compares two such runs, to see what ordinary C++ the feature changes | Project |
| `port-check.sh` | Rebuilds one ported library (json11, snappy, double-conversion, tinyxml2), plain and under AddressSanitizer, runs its own tests and compares its output with the original's | Project: the port in `apps/`, its baselines in `build/` |
| `boost-url/build-tests.sh` | Builds Boost.URL's whole unit-test program from a source tree and runs it | A Boost.URL checkout, the rest of Boost (`$BOOST_ROOT`), `CXX=CLANG` |
| `boost-url/difftest.sh`, `difftest.cc` | Runs generated inputs through the original Boost.URL and through the port and compares every result | The two source trees, both built with `build-tests.sh` |

```sh
export CXX=CLANG BOOST_ROOT=/path/to/boost_1_93_0
bash tools/boost-url/build-tests.sh /path/to/url-original out/orig
bash tools/boost-url/build-tests.sh /path/to/url-port out/port
bash tools/boost-url/difftest.sh /path/to/url-original /path/to/url-port out/orig out/port 200000 1
```

The ported libraries are repositories of their own and are not in this
one. The tests in `apps/` and these scripts are what checks them.

## For the compiler's developers

| Script | What it does |
|---|---|
| `build-clang.sh` | Builds the fork with limits on jobs and memory that suit the machine it was written for |
| `cross-check.py` | Runs the build, the suite, Clang's tests and the cross-checks above in one go and gives one verdict |
| `follow-trunk.sh` | Merges LLVM's newest trunk into the fork in a checkout of its own, builds and tests |

## The playground

The browser build of the compiler is checked in the website's repository,
not here: `playground/tests/examples.mjs` runs the examples, and
`playground/tests/compare.mjs` compiles every test of this suite with the
WebAssembly build and with the native one and compares the errors.
