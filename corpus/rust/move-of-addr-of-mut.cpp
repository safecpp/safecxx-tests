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
// expected-no-diagnostics

#feature on safety

struct S { int v; };

// DIFFERS from rustc: rustc rejects taking the address of the uninitialized
// x; this compiler accepts it, and then also accepts relocating x, as if
// taking its address had initialized it.
int main() safe {
  S x;
  (void)&x;

  S y = rel x;
  drp y;
}
