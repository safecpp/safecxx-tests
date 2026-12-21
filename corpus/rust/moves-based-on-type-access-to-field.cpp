// After a vector is consumed by turning it into an iterator, borrowing one
// of its elements is rejected.
//
// Rust's x.into_iter() becomes the consuming make_iter::iter of rel x, and
// the one Rust expression is split in two statements.
//
// Translated from rust-lang/rust tests/ui/moves/moves-based-on-type-access-to-field.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Foo { std2::string f; long y; };
void consume(std2::string _s) safe {}
template<class A>
void touch(const A^ _a) safe {}

void f20() safe {
  std2::vector<std2::string> x{};
  mut x.push_back(std2::string("hi"));
  auto it = (rel x).std2::make_iter::iter(); // expected-note {{'x' relocated here}}
  consume(mut it.next().or_panic());
  touch(x[0]); // expected-error {{cannot use 'x' of type 'std2::vector<std2::string>' (aka 'std2::vector<basic_string<char>>') after it was relocated}}
}

int main() safe {}
