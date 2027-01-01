// '&&' and '||' don't evaluate their second operand when the first decides:
// a panic there is never reached.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/short-circuit.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

// The condition is there for C++, which wants a return statement in a
// constexpr function; the panic is what the function does.
constexpr bool never(bool reached = true) safe {
  if (reached) std2::panic("evaluated");
  return false;
}
constexpr bool TRUE = true || never();
constexpr bool FALSE = false && never();
static_assert(TRUE);
static_assert(!FALSE);
// The other way round, the panic is reached.
constexpr bool reached = false || never(); // expected-error {{must be initialized by a constant expression}}
