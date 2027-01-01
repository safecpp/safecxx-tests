# Tests translated from other projects

Most of the tests were written for this compiler and are under the licence in
[LICENSE](LICENSE). The ones below are translations of tests from other
projects. Each says so in the comment at its top: the original file, its
version and its licence. A translation of an MIT or Apache-2.0 file is a
derived work and stays under those terms.

| Tests | Translated from | Version | Licence of the original |
|---|---|---|---|
| `corpus/rust/` | The Rust compiler's UI tests (`tests/ui/borrowck`, `nll`, `moves`, `dropck`) in [rust-lang/rust](https://github.com/rust-lang/rust) | commit `90857fc` | MIT or Apache-2.0: [licenses/Rust-LICENSE-MIT](licenses/Rust-LICENSE-MIT), [licenses/Rust-LICENSE-APACHE](licenses/Rust-LICENSE-APACHE) |
| `corpus/rust-const/` | The Rust compiler's UI tests of constant evaluation (`tests/ui/consts`) in rust-lang/rust | commit `90857fc` | MIT or Apache-2.0, as above |
| `std2/rust/` | The Rust standard library's tests (`library/alloctests`, `library/coretests`, `library/std/tests`) in rust-lang/rust | commit `7814736` | MIT or Apache-2.0, as above |
| `corpus/juliet/` | The NIST Juliet Test Suite for C/C++ | 1.3 | A work of the US government, in the public domain |

## How the translations were made

A memory bug in ordinary C++ uses raw pointers or iterators, which safe code
rejects outright, so compiling the original unchanged would only test that
dereferencing a pointer is an error. Each case is rewritten with what Safe
C++ offers (borrows, the `std2` containers, `rel` and `drp`), so that the
borrow checker, the initialization analysis or a runtime panic is what catches
the bug. Both versions are tested: the one with the bug must be rejected, and
the corrected one must compile.

For a Rust test, each `//~ ERROR` marker of the original becomes an expected
error of the translation.

## Tests that need another project's files

These are not in this repository, and the tests that need them are reported
as unsupported when they are absent.

- `apps/` tests each need a checkout of a library ported to Safe C++
  (`--param apps=DIR`, a directory holding the checkouts).
- `upstream/` runs the examples and tests of the Safe C++ proposal,
  [cppalliance/safe-cpp](https://github.com/cppalliance/safe-cpp), from a
  checkout of it (`--param safe_cpp=DIR`).
- `circle/` needs the Circle compiler (`--param circle=PATH`).
