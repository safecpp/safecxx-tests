// Constants of an enumeration, from a tuple, from a constexpr function and
// directly, used as the values a match compares with.
//
// Translated from rust-lang/rust tests/ui/consts/const-pattern-variant.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics

enum class Cake { BlackForest, Marmor };

constexpr (Cake, Cake) BOO = (Cake::Marmor, Cake::BlackForest);
constexpr Cake FOO = BOO.1;
constexpr Cake foo() safe { return Cake::Marmor; }
constexpr Cake WORKS = Cake::Marmor;
constexpr Cake GOO = foo();

constexpr int which(Cake c) safe {
  if (c == FOO) return 1;
  if (c == GOO) return 2;
  if (c == WORKS) return 3;
  return 4;
}
static_assert(which(Cake::BlackForest) == 1);
static_assert(which(Cake::Marmor) == 2);
