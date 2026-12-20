// Replacing the matched value inside a match guard, or the indexed slice
// inside its own index expression, is rejected by rustc, even when the same
// expression first writes to a part of it.
//
// Rust's blocks "{ a; b; false }" become "done(a) && done(b) && false",
// where done() takes a shared borrow and returns true (a parenthesized comma
// builds a tuple here). Rust's temporaries "&mut [&mut [0]]" and "&mut []"
// are named arrays; the empty slice is an empty subslice of one.
//
// Translated from rust-lang/rust tests/ui/borrowck/dont-kill-shallow-borrows-on-child-writes.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

// expected-no-diagnostics

template<class T>
bool done(const T^ _) safe { return true; }

using Opt = std2::optional<const unsigned long^>;

// DIFFERS from rustc: rustc rejects assigning p in the guard of a match on
// (*p).0; this compiler accepts it, so the next arm may bind r from b,
// whose .0 is empty.
void test_match_guard() safe {
  const unsigned long forty_two = 42;
  (Opt, unsigned char) a = (Opt::some(^const forty_two), (unsigned char)0);
  (Opt, unsigned char) b = (Opt::none(), (unsigned char)0);
  (Opt, unsigned char)^ p = ^a;
  match ((*p).0) {
    .some(_) if done((*p).1 = 1) && done(p = ^b) && false => void(0); // rustc: ERROR cannot assign `p` in match guard
    .some(r) => std2::println(*r);
    .none => void(0);
  };
}

// DIFFERS from rustc: rustc rejects assigning x inside the index expression
// of x[0][...]; this compiler accepts it.
void test_indexing() safe {
  [unsigned; 1] inner { 0 };
  [[unsigned; dyn]^; 1] outer { ^inner };
  [unsigned; 1] inner2 { 0 };
  [[unsigned; dyn]^; 1] outer2 { ^inner2 };
  [[unsigned; dyn]^; dyn]^ x = ^outer;
  [[unsigned; dyn]^; dyn]^ all2 = ^outer2;
  [[unsigned; dyn]^; dyn]^ y = std2::subslice(all2, 0, 0);
  unsigned _ = x[0][done(x[0][0] = 1) && done(x = y) ? 0 : 0]; // rustc: ERROR cannot assign `x` in indexing expression
}

int main() safe { }
