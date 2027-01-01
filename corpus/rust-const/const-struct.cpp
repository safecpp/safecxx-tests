// Constant structs: equality whatever the order the fields were named in, a
// constant borrow of one, and one made from another with a field changed.
//
// Translated from rust-lang/rust tests/ui/consts/const-struct.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
struct foo {
  int a; int b; int c;
  constexpr bool operator==(const self^, const foo^ other) safe {
    return self->a == other->a && self->b == other->b && self->c == other->c;
  }
};
constexpr foo with_a(foo base, int a) safe { base.a = a; return base; }

constexpr foo x{.a = 1, .b = 2, .c = 3};
constexpr foo y{.a = 1, .b = 2, .c = 3};
constexpr foo z_value{.a = 10, .b = 22, .c = 12};
constexpr const foo^ z = ^const z_value;
constexpr foo w = with_a(x, 5);

static_assert(x.b == 2);
static_assert(x == y);
static_assert(z->b == 22);
static_assert(w.a == 5);
static_assert(w.c == 3);
