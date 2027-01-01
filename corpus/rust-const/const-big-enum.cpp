// Constants of a choice whose alternatives have no payload, one payload and
// a payload of two, each matched in a constant.
//
// Translated from rust-lang/rust tests/ui/consts/const-big-enum.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
choice Foo { Bar(unsigned), Baz, Quux(unsigned long long, unsigned short) };
constexpr Foo X = .Baz;
constexpr Foo Y = .Bar(2654435769u);
constexpr Foo Z = .Quux(0x123456789abcdef0ull, (unsigned short)0x1234);

constexpr bool is_baz(const Foo^ f) safe {
  return match(*f) -> bool { .Baz => true; _ => false; };
}
constexpr unsigned bar(const Foo^ f) safe {
  return match(*f) -> unsigned { .Bar(s) => s; _ => 0; };
}
constexpr bool quux(const Foo^ f) safe {
  return match(*f) -> bool {
    .Quux([d, h]) => d == 0x123456789abcdef0ull && h == 0x1234;
    _ => false;
  };
}
static_assert(is_baz(X));
static_assert(bar(Y) == 2654435769u);
static_assert(quux(Z));
static_assert(!is_baz(Y) && bar(Z) == 0 && !quux(X));
