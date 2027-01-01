// Constants of a choice without payloads, matched in constants, one of
// them before its declaration is complete in Rust; here declared first.
//
// Translated from rust-lang/rust tests/ui/consts/const-nullary-enum.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
choice Foo { Bar, Baz, Boo };
constexpr Foo X = .Bar;
constexpr Foo Y = .Baz;

constexpr bool is_bar(const Foo^ f) safe {
  return match(*f) -> bool { .Bar => true; .Baz | .Boo => false; };
}
constexpr bool is_baz(const Foo^ f) safe {
  return match(*f) -> bool { .Baz => true; .Bar | .Boo => false; };
}
static_assert(is_bar(X));
static_assert(is_baz(Y));
static_assert(!is_bar(Y) && !is_baz(X));
