// Assigning to, or mutably borrowing, the matched value inside a match guard
// is rejected by rustc: a later arm could bind a payload that the guard
// replaced.
//
// Rust's guard blocks "{ x = ...; false }" become "done(x = ...) && false",
// where done() takes a shared borrow and returns true (a parenthesized comma
// builds a tuple here). Rust's "let y = &mut x; *y = ..." becomes
// "*(^x) = ...". The second Rust function, if_let_guard, repeats the same
// cases with if-let guards, which the dialect lacks; it is left out.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-mutate-in-guard.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

// expected-no-diagnostics

template<class T>
bool done(const T^ _) safe { return true; }

choice Enum/(a) {
  A(const int^/a),
  B(bool)
};

// DIFFERS from rustc: rustc rejects assigning x, and mutably borrowing x,
// in a guard of a match on x; this compiler accepts both.
int if_guard() safe {
  int n = 42;
  Enum x = Enum::A(^const n);
  return match (x) -> int {
    .A(_) if done(x = Enum::B(false)) && false => 1;      // rustc: ERROR cannot assign `x` in match guard
    .A(_) if done(*(^x) = Enum::B(false)) && false => 1;  // rustc: ERROR cannot mutably borrow `x` in match guard
    .A(p) => *p;
    .B(_) => 2;
  };
}

int main() safe { }
