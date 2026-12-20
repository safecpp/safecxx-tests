// Reading through an uninitialized borrow of a borrow is rejected, and so is
// reading a field of a struct that was never initialized.
//
// Rust's "&&T" is written "const T^ const^". Rust's two cases with
// S<&&i32, &&i32> are left out: a class with borrow members has no default
// constructor here, so such a variable can't be declared without an
// initializer at all.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-uninit-ref-chain.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class X, class Y>
struct S {
  X x;
  Y y;
};

// DIFFERS from rustc: rustc rejects assigning a field of the uninitialized
// struct a (E0381, partial initialization); this compiler accepts it, and
// rejects only a later read of a field that was never assigned.
int main() safe {
  {
    const std2::box<int>^ const^ x;             // expected-note {{'x' declared here}}
    const std2::box<int>^ _y = ^const **x;      // expected-error {{cannot use uninitialized object 'x' of type 'const std2::box<int> ^const ^'}}
  }
  {
    const S<int, int>^ const^ x;                // expected-note {{'x' declared here}}
    const S<int, int>^ _y = ^const **x;         // expected-error {{cannot use uninitialized object 'x' of type 'const S<int, int> ^const ^'}}
  }
  {
    const int^ const^ x;                        // expected-note {{'x' declared here}}
    const int^ _y = ^const **x;                 // expected-error {{cannot use uninitialized object 'x' of type 'const int ^const ^'}}
  }
  {
    S<int, int> a;
    a.x = 0;                                    // rustc: ERROR E0381
    const int^ _b = ^const a.x;
  }
  {
    S<int, int> a;                              // expected-note {{'a' declared here}}
    a.x = 0;                                    // rustc: ERROR E0381
    const int^ _b = ^const a.y;                 // expected-error {{cannot use uninitialized object 'a.y' of type 'int'}}
  }
}
