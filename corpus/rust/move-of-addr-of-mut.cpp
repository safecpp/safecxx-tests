// Taking the address of an uninitialized variable does not initialize it.
//
// std::ptr::addr_of_mut!(x) becomes &x, which makes a raw pointer. S has a
// member so that its declaration without an initializer leaves it
// uninitialized (an empty class is initialized by default-initialization).
//
// Translated from rust-lang/rust tests/ui/moves/move-of-addr-of-mut.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S { int v; };

// In safe code an address can't be written through, so taking it reads x.
int main() safe {
  S x; // expected-note {{'x' declared here}}
  (void)&x; // expected-error {{cannot use uninitialized object 'x' of type 'S'}}

  S y = rel x;
  drp y;
}
