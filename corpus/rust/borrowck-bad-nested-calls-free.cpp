// A later argument can't mutably borrow (and so free) a box whose contents
// an earlier argument already borrowed.
//
// Rust's implicit() and explicit() are identical in the source; both are
// kept, explicit() renamed explicit_() because explicit is a C++ keyword.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-bad-nested-calls-free.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

unsigned long rewrite(std2::box<unsigned long>^ v) safe {
  *v = std2::box<unsigned long>(22);
  return **v;
}

unsigned long add(const unsigned long^ v, unsigned long w) safe {
  return *v + w;
}

void implicit() safe {
  std2::box<unsigned long> a(1);
  // Note the danger here:
  //
  //    the pointer for the first argument has already been
  //    evaluated, but it gets freed when evaluating the second
  //    argument!
  add( // expected-note {{borrow later used here}}
    ^const *a, // expected-note {{shared borrow of '*a' created here}}
    rewrite(^a)); // expected-error {{cannot mutably borrow 'a' while it is borrowed}}
}

void explicit_() safe {
  std2::box<unsigned long> a(1);
  add( // expected-note {{borrow later used here}}
    ^const *a, // expected-note {{shared borrow of '*a' created here}}
    rewrite(^a)); // expected-error {{cannot mutably borrow 'a' while it is borrowed}}
}

int main() safe {}
