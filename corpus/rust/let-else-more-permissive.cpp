// A value whose destructor may read through a borrow must not outlive what
// it borrows: storing a borrow of a later-declared local, which is destroyed
// first, is rejected.
//
// Rust's tuple patterns become one declaration per binding, in the same
// order, so the bindings are destroyed in the same order. Rust's let-else
// has no counterpart, so the second block is written like the first; the
// promoted constant &0 becomes a borrow of a local that outlives the blocks.
//
// Translated from rust-lang/rust tests/ui/dropck/let-else-more-permissive.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T>
struct Struct {
  T f;
  ~Struct() safe {}
};

int main() safe {
  int zero = 0;
  {
    Struct<const int^> long1 { ^const zero };
    int short1 = 1;
    long1.f = ^const short1; // expected-note {{shared borrow of 'short1' created here}}
  } // expected-error {{'short1' goes out of scope while it is still borrowed}}
    // expected-note@-1 {{borrow later used here, through 'long1'}}
  {
    Struct<const int^> long2 { ^const zero };
    int short2 = 1;
    long2.f = ^const short2; // expected-note {{shared borrow of 'short2' created here}}
  } // expected-error {{'short2' goes out of scope while it is still borrowed}}
    // expected-note@-1 {{borrow later used here, through 'long2'}}
  {
    std2::box<int> tmp(0);
    Struct<const std2::box<int>^> long3 { ^const tmp };
    std2::box<int> short3(1);
    long3.f = ^const short3; // expected-note {{shared borrow of 'short3' created here}}
  } // expected-error {{cannot drop 'short3' while it is borrowed}}
    // expected-note@-1 {{borrow later used here, through 'long3'}}
}
