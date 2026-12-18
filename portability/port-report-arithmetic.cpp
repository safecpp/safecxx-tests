// -fsafecxx-port-report lists, per function, the integer arithmetic whose
// C++ meaning a Rust translation must keep by hand: unsigned operations that
// can wrap (Rust's operators check for overflow) and operations on integers
// narrower than int (C++ computes them in int).
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t/report.json %s
// RUN: FileCheck %s --input-file=%t/report.json

#feature on safety

using u32 = unsigned int;
using usize = unsigned long;

// CHECK:      "name": "hash",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "unsigned_wrap",
// CHECK-NEXT:     "operator": "*",
// CHECK-NEXT:     "type": "unsigned int",
// CHECK-NEXT:     "rust": "u32",
// CHECK-NEXT:     "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+3]]:40"
// CHECK-NEXT:   }
// CHECK-NEXT: ]
u32 hash(u32 x) safe { return (x ^ 7u) * 2654435761u; }

// A loop counter tested by the loop's condition isn't listed.
// CHECK:      "name": "sum",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "unsigned_wrap",
// CHECK-NEXT:     "operator": "+=",
// CHECK-NEXT:     "type": "u32",
// CHECK:          "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+6]]:7"
// CHECK-NEXT:   }
// CHECK-NEXT: ]
u32 sum(const [unsigned char; dyn]^ s) safe {
  u32 t = 0;
  for (usize i = 0; i < (*s)~length; ++i)
    t += (*s)[i];
  return t;
}

// At the width of size_t, subtraction and decrement are listed, addition
// isn't.
// CHECK:      "name": "back",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "unsigned_wrap",
// CHECK-NEXT:     "operator": "-",
// CHECK-NEXT:     "type": "usize",
// CHECK-NEXT:     "rust": "u64",
// CHECK-NEXT:     "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+3]]:37"
// CHECK-NEXT:   }
// CHECK-NEXT: ]
usize back(usize n) safe { return n - 2; }
// CHECK:      "name": "next",
// CHECK:      "arithmetic": []
usize next(usize i) safe { return i + 1; }
// CHECK:      "name": "down",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "unsigned_wrap",
// CHECK-NEXT:     "operator": "--",
// CHECK:          "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+1]]:28"
void down(usize^ i) safe { --*i; }

// CHECK:      "name": "negate",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "unsigned_wrap",
// CHECK-NEXT:     "operator": "-",
// CHECK:          "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+1]]:33"
u32 negate(u32 x) safe { return -x; }

// Bytes are promoted to int.
// CHECK:      "name": "digit",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "integer_promotion",
// CHECK-NEXT:     "operator": "-",
// CHECK-NEXT:     "type": "unsigned char",
// CHECK-NEXT:     "rust": "u8",
// CHECK-NEXT:     "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+3]]:44"
// CHECK-NEXT:   }
// CHECK-NEXT: ]
int digit(unsigned char c) safe { return c - '0'; }
// CHECK:      "name": "widen",
// CHECK:      "arithmetic": [
// CHECK-NEXT:   {
// CHECK-NEXT:     "kind": "integer_promotion",
// CHECK-NEXT:     "operator": "<<",
// CHECK:          "location": "{{.*}}port-report-arithmetic.cpp:[[@LINE+1]]:44"
int widen(unsigned char c) safe { return c << 8; }

// Signed int arithmetic and constant expressions aren't listed.
// CHECK:      "name": "plain",
// CHECK:      "arithmetic": []
int plain(int a, int b) safe { return a + b * 2; }
// CHECK:      "name": "constant",
// CHECK:      "arithmetic": []
u32 constant() safe { return 0u - 1u; }
