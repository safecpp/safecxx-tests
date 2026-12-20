// Taking a raw address of a variable conflicts with live borrows of it in
// rustc: a mutable raw address with a shared borrow live, and any raw
// address with a mutable borrow live.
//
// Rust's "&raw mut x" / "&raw const x" are the address-of operator, and
// drop(y) a call to a by-value drop function.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrow-raw-address-of-borrowed.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template<class T>
void drop(T _) safe { }

void address_of_shared() safe {
  int x = 0;
  const int^ y = ^const x;   // expected-note {{shared borrow of 'x' created here}}
  int* q = &x;               // expected-error {{cannot take a mutable address of 'x' while it is borrowed}}
  drop(y);                   // expected-note {{borrow later used here, through 'y'}}
}

void address_of_mutably_borrowed() safe {
  int x = 0;
  int^ y = ^x;               // expected-note 2 {{mutable borrow of 'x' created here}}
  const int* p = &x;         // expected-error {{cannot take a mutable address of 'x' while it is mutably borrowed}}
  int* q = &x;               // expected-error {{cannot take a mutable address of 'x' while it is mutably borrowed}}
  drop(y);                   // expected-note 2 {{borrow later used here, through 'y'}}
}

int main() safe { }
