// A class is printed with the constraints on its lifetime parameters.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s | FileCheck %s

#feature on safety

// CHECK: struct both/(a, b where a : b, b : static) {
struct both/(a, b where a : b, b : static) { const int^/a p; const int^/b q; };
// CHECK: struct typed/(a where T : a) {
template <class T> struct typed/(a where T : a) { const T^/a p; };
