// Calling a function whose outlives-constraint the caller can't prove is
// rejected.
//
// Translated from rust-lang/rust tests/ui/nll/where_clauses_in_functions.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template <class T, class U> struct Pair { T first; U second; };

auto foo/(a, b where a : b)(const int^/a x, const int^/b y) -> const int^/b {
  return y;
}

auto bar/(a, b)(const int^/a x, const int^/b y) -> const int^/b { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  return foo(x, y); // expected-error {{lifetime may not live long enough: /a must outlive /b}}
}
