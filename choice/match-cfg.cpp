// The CFG of a match: the operand, then each arm's test (terminated by the
// arm's pattern), the bindings' expressions, the guard (terminated by
// "match guard") and the arm's expression, joining at the match. A failed
// test or guard goes to the next arm's test. The static analyzer stops at a
// match's tests rather than modeling them.
// REQUIRES: safecxx, static-analyzer
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -analyze \
// RUN:   -Xclang -analyzer-checker=debug.DumpCFG,core %s 2>&1 | FileCheck %s

#feature on safety

choice C {
  default a,
  b(int),
};

// CHECK-LABEL: int f(C c)
int f(C c) {
  return match(c) {
    .b(x) if x > 1 => x;
    .b(1 | 2) => 2;
    _ => 0;
  };
}
// CHECK:      [B1]
// CHECK-NEXT:   1: match ([B12.1]) { .b(x) if [B9.4] => [B8.2]; .b(1 | 2) => [B3.1]; _ => [B2.1]; }
// CHECK-NEXT:   2: return [B1.1];
// CHECK-NEXT:   Preds (3): B2 B3 B8
// CHECK:      [B2]
// CHECK-NEXT:   1: 0
// CHECK-NEXT:   Preds (1): B4
// CHECK:      [B3]
// CHECK-NEXT:   1: 2
// CHECK-NEXT:   Preds (1): B4
// CHECK:      [B4]
// CHECK-NEXT:   1: [B7.6] && [B6.6] || [B5.6]
// CHECK-NEXT:   T: match .b(1 | 2)
// CHECK-NEXT:   Preds (3): B5 B6 B7
// CHECK-NEXT:   Succs (2): B3 B2
// CHECK:      [B7]
// CHECK:        2: [B7.1].choice.tag
// CHECK:        T: [B7.6] && ...
// CHECK-NEXT:   Preds (2): B9 B11
// CHECK:      [B8]
// CHECK-NEXT:   1: x
// CHECK-NEXT:   2: [B8.1] (ImplicitCastExpr, LValueToRValue, int)
// CHECK-NEXT:   Preds (1): B9
// CHECK-NEXT:   Succs (1): B1
// CHECK:      [B9]
// CHECK-NEXT:   1: x
// CHECK:        4: [B9.2] > [B9.3]
// CHECK-NEXT:   T: match guard
// CHECK-NEXT:   Preds (1): B10
// CHECK-NEXT:   Succs (2): B8 B7
// CHECK:      [B10]
// CHECK-NEXT:   1: decomposition
// CHECK-NEXT:   2: [B10.1].choice.storage
// CHECK-NEXT:   3: [B10.2].b
// CHECK-NEXT:   Preds (1): B11
// CHECK-NEXT:   Succs (1): B9
// CHECK:      [B11]
// CHECK:        6: [B11.4] == [B11.5]
// CHECK-NEXT:   T: match .b(x)
// CHECK-NEXT:   Preds (1): B12
// CHECK-NEXT:   Succs (2): B10 B7
// CHECK:      [B12]
// CHECK-NEXT:   1: c
// CHECK-NEXT:   2: C & [] = mut c;
// CHECK-NEXT:   Preds (1): B13
// CHECK-NEXT:   Succs (1): B11

// A concise match's test leads to the match either way.
// CHECK-LABEL: bool g(C c)
bool g(C c) {
  return match(c; .a);
}
// CHECK:      [B1]
// CHECK-NEXT:   1: match ([B3.1]; .a)
// CHECK-NEXT:   2: return [B1.1];
// CHECK-NEXT:   Preds (2): B2 B2
// CHECK:      [B2]
// CHECK:        T: match .a
// CHECK-NEXT:   Preds (1): B3
// CHECK-NEXT:   Succs (2): B1 B1

// The last arm can't fail: its test has a null failure edge.
// CHECK-LABEL: int h(C c)
int h(C c) {
  return match(c) {
    .a => 1;
    .b(_) => 2;
  };
}
// CHECK:      T: match .b(_)
// CHECK-NEXT:   Preds (1): B{{[0-9]+}}
// CHECK-NEXT:   Succs (2): B{{[0-9]+}} NULL
