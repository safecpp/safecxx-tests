// Constants of a structure made by a constexpr function, compared with a
// value (issue 46114), and constants of an enumeration with a negative
// value (signed_enum_discr.rs, issue 49181).
//
// Translated from rust-lang/rust tests/ui/consts/match-const-fn-structs.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

struct A {
  unsigned value;
  constexpr bool operator==(const self^, const A^ rhs) safe { return self->value == rhs->value; }
};
constexpr A make(unsigned value) safe { return A{value}; }
constexpr A A_1 = make(1);
constexpr A A_2 = make(2);

constexpr int which(A a) safe {
  if (a == A_1) return 1;
  if (a == A_2) return 2;
  return 0;
}
static_assert(which(make(42)) == 0);
static_assert(which(make(2)) == 2);

enum class Signed : signed char { B = -1, C = 1 };
constexpr Signed D = Signed::B;
static_assert(Signed::C != D);
static_assert(static_cast<int>(D) == -1);
