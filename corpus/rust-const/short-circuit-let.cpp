// '&&' and '||' beside local variables, and with a return as the second
// operand. A return is a statement in C++, so Rust's "true || return false"
// is written with the match arm that returns, which is the form Safe C++ has
// for a jump inside an expression.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/short-circuit-let.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

// let _ = true && { x = 1; false };
constexpr bool set_then_false(int^ x) safe {
  *x = 1;
  return false;
}
constexpr int X() safe {
  int x = 0;
  bool ignored = true && set_then_false(^x);
  return x;
}
constexpr bool Y() safe {
  bool x = true && false || true;
  return x;
}
// x = true || return false: the return is not reached.
constexpr bool truthy() safe {
  bool x = true || match(0) -> bool { _ => return false; };
  return x;
}
// x = true && return false: it is.
constexpr bool falsy() safe {
  bool x = true && match(0) -> bool { _ => return false; };
  return x;
}
static_assert(Y());
static_assert(X() == 1);
static_assert(truthy());
static_assert(!falsy());
