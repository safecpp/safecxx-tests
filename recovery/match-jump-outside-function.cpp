// A match arm that returns, breaks or continues needs an enclosing function;
// a match in a namespace-scope or default member initializer has none.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: :[[@LINE+5]]:{{[0-9]+}}: error: a match arm can be 'return' only inside a function
// CHECK: :[[@LINE+7]]:{{[0-9]+}}: error: a match arm can be 'break' only inside a function
// CHECK: {{[0-9]+ errors? generated}}
#feature on safety

int v = match (1) -> int { _ => return 1; };

struct S {
  int m = match (1) -> int { _ => break; };
};
