// Indexing a vector mutably with an index computed from the vector itself.
//
// Translated from rust-lang/rust tests/ui/borrowck/suggest-storing-local-var-for-vector.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety
#include <std2.h>

// DIFFERS from rustc: rustc rejects reading vec.len() in the index while
// IndexMut has vec mutably borrowed (IndexMut gets no two-phase borrow);
// this compiler accepts it, treating the mutable borrow for operator[] as
// two-phase, so the shared read in the argument comes first. Not a
// soundness issue: the read ends before the mutable borrow is used.
int main() safe {
  std2::vector<unsigned> vec {};
  mut vec.resize(420, 0u);
  mut vec[vec.size() - 1] = 123;
}
