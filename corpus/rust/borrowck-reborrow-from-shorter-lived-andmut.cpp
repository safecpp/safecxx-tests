// Reborrowing through a shorter-lived mutable borrow can't produce a borrow
// with the longer lifetime.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-reborrow-from-shorter-lived-andmut.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S/(a) { int^/a pointer; };

auto copy_borrowed_ptr/(a, b)(S/b ^/a p) -> S/b { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  return S { ^*p->pointer }; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
}
