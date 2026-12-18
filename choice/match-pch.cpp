// Match expressions survive a precompiled header: patterns, tests, guards and
// bindings are read back, and a template containing a match is instantiated
// from the header.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header \
// RUN:   -Xclang -emit-pch %s -o %t/match.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -DWRONG \
// RUN:   -Xclang -verify -Xclang -include-pch -Xclang %t/match.pch %s
// RUN: %safecxx -std=c++20 -fsyntax-only \
// RUN:   -Xclang -include-pch -Xclang %t/match.pch \
// RUN:   -Xclang -ast-dump-all -Xclang -ast-dump-filter=pick %s | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

choice C {
  default a,
  b(int),
};

inline int pick(C c) {
  return match(c) {
    .b(x) | .b(x @ 7) if x > 0 => x;
    .b(_) => -1;
    _ => 0;
  };
}

template <class T> int pick_generic(T t) {
  return match(t) {
    .b(x) => x;
    _ => 0;
  };
}

inline bool has_b(C c) { return match(c; .b); }

template <class T> int bump(T t) {
  return match(t) {
    .b(^x) => (*x = 1);
    _ => 0;
  };
}

#else

int use(C c) {
  return pick(c) + pick_generic(c) + has_b(c);
}

#ifdef WRONG
// The PCH records the header's '#feature on safety', so the instantiation
// sees safety on: without 'match(mut ...)' a borrow binding is shared.
int wrong(C c) {
  return pick_generic(1) // expected-error@33 {{pattern '.b' cannot match a value of type 'int', which is not a choice type}} \
                         // expected-note {{in instantiation of function template specialization 'pick_generic<int>' requested here}}
         + bump(c); // expected-error@42 {{read-only variable is not assignable}} \
                    // expected-note {{in instantiation of function template specialization 'bump<C>' requested here}}
}
#endif

#endif

// CHECK-LABEL: FunctionDecl {{.*}} imported {{.*}} pick 'int (C)'
// CHECK:      SafeCxxMatchExpr {{.*}} 'int' arms 3
// CHECK-NEXT: |-DeclStmt
// CHECK-NEXT: | `-DecompositionDecl {{.*}} 'C &'
// CHECK-NEXT: |   `-ParenExpr {{.*}} 'C' lvalue mut
// CHECK:      |-SafeCxxPattern {{.*}} or
// CHECK-NEXT: | |-SafeCxxPattern {{.*}} alternative .b index 1
// CHECK-NEXT: | | `-SafeCxxPattern {{.*}} binding Binding {{.*}} 'x' 'int'
// CHECK-NEXT: | `-SafeCxxPattern {{.*}} alternative .b index 1
// CHECK-NEXT: |   `-SafeCxxPattern {{.*}} binding Binding {{.*}} 'x' 'int'
// CHECK-NEXT: |     `-SafeCxxPattern {{.*}} value
// CHECK:      |-BinaryOperator {{.*}} 'bool' '>'
// CHECK:      | `-DeclRefExpr {{.*}} Binding {{.*}} 'x' 'int'
