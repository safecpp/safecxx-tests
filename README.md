# Safe C++ tests

The test suite of the [Safe C++ compiler](https://github.com/safecpp/llvm-project),
a fork of Clang that implements the Safe C++ proposal (P3390): close to
1,000 tests of the language, the borrow checker, the `std2` library and the
migration tools. Documentation for the compiler is at
<https://safecpp.github.io>.

Use it to check a compiler you downloaded or built, or to see by example what
the compiler accepts and rejects.

## Running the tests

You need:

- A Safe C++ compiler: a [release package](https://github.com/safecpp/llvm-project/releases)
  unpacked anywhere, or a build of the fork.
- Python 3 with `lit`, and `pyyaml` for one test: `pip install lit pyyaml`.
- A C++ standard library that has `<format>`: GCC 13's or later on Linux.
- `FileCheck` and `split-file` from LLVM. Release packages from 0.1.2 have
  both in `bin/`. For an older package install your distribution's LLVM
  tools, or pass `--param filecheck=PATH`.

Then, from the directory that holds this file:

```sh
lit -v --param safecxx=/path/to/package/bin/clang .
```

The run takes one to two minutes on a recent machine. It ends with the
totals, and before them one line for each test that failed.

Tests write to `Output/` here. `--param output=DIR` sends that elsewhere.
To run part of the suite, name a directory or a file in place of `.`:

```sh
lit -v --param safecxx=/path/to/package/bin/clang borrow std2/unit
```

## What to expect

A test is *unsupported* when it needs something that isn't there. With a
release package that is mostly the sanitizer runtimes, which the packages
leave out.

| Compiler | Platform | Tests | Passed | Failed | Unsupported |
|---|---|---|---|---|---|
| Release 0.1.1 | Linux x86-64 | 988 | 799 | 0 | 189 |

Of the unsupported ones about 175 need a sanitizer runtime, 9 a ported
library and 3 the Circle compiler; the rest need a tool only a build of the
fork has. A build of the fork with the sanitizer
runtimes and those tools runs all but two.

The tests on the `main` branch follow the compiler's development. A test
added for a later fix can fail with an older release.

Windows: the compiler is built and released for Windows, but this suite was
written on Linux and has not passed there. Expect failures that are faults of
the tests, not of the compiler.

## What is here

| Directory | Tests of |
|---|---|
| `syntax/`, `feature/` | The dialect's syntax, and `#feature on safety` |
| `safe-context/`, `unsafe/` | What safe code may not do, and `unsafe` |
| `borrow/`, `lifetime/`, `mut/`, `self/` | Borrows, lifetimes and the borrow checker |
| `rel/` | Relocation, and use after a move |
| `choice/`, `tuple/`, `array/`, `interface/`, `member-pack/` | Choice types and `match`, tuples, arrays and slices, interfaces |
| `panic/` | Bounds, overflow and the other run-time checks |
| `std2/`, `std2-support/` | The `std2` library: `std2/unit/` are its unit tests, `std2/rust/` translations of the Rust standard library's tests |
| `corpus/` | Memory-safety bugs from the Rust compiler's tests and from NIST Juliet, translated; `corpus/rust-const/` holds the Rust compiler's tests of constant evaluation, translated |
| `docs/`, `programs/`, `c-migration/` | The programs in the documentation, larger programs, and a C program taken to Safe C++ in stages |
| `compat/`, `portability/` | Use with ordinary C++, with other compilers, and the check that code can be ported to Rust |
| `fixit/`, `format/`, `tools/` | Fix-its, clang-format, clang-tidy, clangd and the migration scripts |
| `recovery/`, `friction/` | Error recovery, and cases that were awkward to port |
| `fuzz/` | Fuzz drivers that compare `std2` with `std` |
| `apps/`, `upstream/`, `circle/` | Tests that need another project's files; see [THIRD_PARTY.md](THIRD_PARTY.md) |

A test is a source file whose first comment lines say how to run it (`RUN:`)
and what it needs (`REQUIRES:`). Expected errors are written beside the code
that causes them, as `// expected-error {{...}}`, or checked with `FileCheck`.

## Parameters

Each is given as `--param name=value`.

| Parameter | Meaning |
|---|---|
| `safecxx` | The compiler. `$SAFECXX` does the same |
| `output` | Where tests write. Default: `Output/` |
| `filecheck` | `FileCheck`, when it is neither beside the compiler nor on `PATH` |
| `std` | Compile the tests that name C++20 at another standard, for example `c++26` |
| `std2` | `module` uses `import std2;` where tests include `<std2.h>` |
| `stdlib` | `libc++` runs with libc++ in place of libstdc++; it needs a build of libc++ |
| `check` | `behaviour` compares where errors are reported and ignores their wording |
| `apps`, `safe_cpp`, `circle` | Other projects' files; see [THIRD_PARTY.md](THIRD_PARTY.md) |

## Reproducing our checks

The suite is one part of how the compiler is checked. The rest is scripts,
all in `tools/`: comparisons with rustc and Polonius, fuzzing of std2 and of
the parser, the checks of constant evaluation (coverage, generated tables,
mutations), the other build modes and the ported libraries.
[tools/README.md](tools/README.md) says what each one does, what it needs
and the command to run it. Some need only this repository and a compiler;
the ones that rebuild the compiler need its sources beside this directory.

## In CI

[.github/workflows/suite.yml](.github/workflows/suite.yml) downloads a named
release and runs the suite against it. It is started by hand, with the
version to test.

## Reporting a failure

A test that fails with a release it should pass is a fault worth reporting:
open an issue on [safecpp/llvm-project](https://github.com/safecpp/llvm-project/issues)
with the compiler's version (`clang++ --version`), your platform, and the
test's output from `lit -v`.

## Licence

Apache License 2.0 with LLVM Exceptions, the same as the compiler; see
[LICENSE](LICENSE). Some tests are translations of other projects' tests and
keep those projects' terms; see [THIRD_PARTY.md](THIRD_PARTY.md).
