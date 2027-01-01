// Every element of an array expression is evaluated, also the one the index
// doesn't pick: the subtraction that overflows is an error.
// 
// Written for int: unsigned subtraction wraps in C++.
//
// Translated from rust-lang/rust tests/ui/consts/const-eval/conditional_array_execution.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety

constexpr int X = -2147483647;
constexpr int Y = 6;
constexpr [int; 2] both{X - Y, Y - X}; // expected-error {{must be initialized by a constant expression}}
constexpr int FOO = both[X < Y ? 1 : 0]; // expected-error {{must be initialized by a constant expression}}
