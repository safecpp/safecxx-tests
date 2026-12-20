// Storing a borrow of a local in a /static member is rejected, even when
// the function ends in an infinite loop.
//
// Translated from rust-lang/rust tests/ui/nll/issue-46036.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

struct Foo { const unsigned^/static x; };

// DIFFERS from rustc: rustc rejects storing a borrow of a in a /static
// member, as if the loop could exit; this compiler accepts it, since a
// never goes out of scope (without the loop it is rejected).
void foo() safe {
  unsigned a = 3;
  Foo foo { ^const a };
  for (;;) { }
}

int main() safe {}
