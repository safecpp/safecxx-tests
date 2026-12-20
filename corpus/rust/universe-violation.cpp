// A pointer to a function taking and returning /static borrows can't be
// converted to a pointer to a function that does so for any lifetime.
//
// make_it is declared without a body (Rust's is panic!()). Rust's
// std::mem::drop is a function template drop here.
//
// Translated from rust-lang/rust tests/ui/nll/relate_tys/universe-violation.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

using StaticFn = auto(const unsigned^/static) safe -> const unsigned^/static;
using AnyFn = auto(const unsigned^) safe -> const unsigned^;

StaticFn* make_it() safe;

template<class T> void drop(T x) safe { }

int main() safe {
  auto a = make_it();
  AnyFn* b = a; // expected-error {{cannot initialize a variable of type 'AnyFn *'}}
  drop(a);
}
