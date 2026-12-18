// The AST of a match expression: the operand variable, each arm's pattern,
// test, guard and expression; and its printed form.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only \
// RUN:   -Xclang -ast-dump -Xclang -ast-dump-filter=f %s | FileCheck %s
// RUN: %safecxx -std=c++20 -fsyntax-only \
// RUN:   -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT

#feature on safety
// expected-no-diagnostics

choice C {
  default a,
  b(int),
};

int f(C c) {
  return match(c) {
    .b(x) if x > 1 => x;
    .b(1 | 2) => 2;
    v @ .a => 3;
    _ => 0;
  };
}

bool g(C c) {
  return match(c; .a);
}

// CHECK-LABEL: FunctionDecl {{.*}} f 'int (C)'
// CHECK:      SafeCxxMatchExpr {{.*}} 'int' arms 4
// CHECK-NEXT: |-DeclStmt
// CHECK-NEXT: | `-DecompositionDecl {{.*}} implicit used 'C &' cinit
// CHECK-NEXT: |   `-ParenExpr {{.*}} 'C' lvalue mut
// CHECK-NEXT: |     `-DeclRefExpr {{.*}} 'c' 'C'
// CHECK-NEXT: |-SafeCxxPattern {{.*}} alternative .b index 1
// CHECK-NEXT: | `-SafeCxxPattern {{.*}} binding Binding {{.*}} 'x' 'int'
// CHECK-NEXT: |-BinaryOperator {{.*}} 'bool' '=='
// CHECK-NEXT: | |-ImplicitCastExpr {{.*}} 'int' <IntegralCast>
// CHECK-NEXT: | | `-ImplicitCastExpr {{.*}} 'unsigned char' <LValueToRValue>
// CHECK-NEXT: | |   `-MemberExpr {{.*}} 'unsigned char' lvalue .choice.tag
// CHECK-NEXT: | |     `-DeclRefExpr {{.*}} 'C' lvalue Decomposition
// CHECK-NEXT: | `-IntegerLiteral {{.*}} 'int' 1
// CHECK-NEXT: |-BinaryOperator {{.*}} 'bool' '>'
// CHECK-NEXT: | |-ImplicitCastExpr {{.*}} 'int' <LValueToRValue>
// CHECK-NEXT: | | `-DeclRefExpr {{.*}} Binding {{.*}} 'x' 'int'
// CHECK-NEXT: | `-IntegerLiteral {{.*}} 'int' 1
// CHECK-NEXT: |-ImplicitCastExpr {{.*}} 'int' <LValueToRValue>
// CHECK-NEXT: | `-DeclRefExpr {{.*}} 'int' lvalue Binding {{.*}} 'x' 'int'
// CHECK-NEXT: |-SafeCxxPattern {{.*}} alternative .b index 1
// CHECK-NEXT: | `-SafeCxxPattern {{.*}} or
// CHECK-NEXT: |   |-SafeCxxPattern {{.*}} value
// CHECK:      |-BinaryOperator {{.*}} 'bool' '&&'
// CHECK:      | `-BinaryOperator {{.*}} 'bool' '||'
// CHECK-NEXT: |   |-BinaryOperator {{.*}} 'bool' '=='
// CHECK-NEXT: |   | |-ImplicitCastExpr {{.*}} 'int' <LValueToRValue>
// CHECK-NEXT: |   | | `-MemberExpr {{.*}} 'int' lvalue .b
// CHECK-NEXT: |   | |   `-MemberExpr {{.*}} lvalue .choice.storage
// CHECK:      |-<<<NULL>>>
// CHECK-NEXT: |-IntegerLiteral {{.*}} 'int' 2
// CHECK-NEXT: |-SafeCxxPattern {{.*}} binding Binding {{.*}} 'v' 'C'
// CHECK-NEXT: | `-SafeCxxPattern {{.*}} alternative .a index 0
// CHECK:      |-SafeCxxPattern {{.*}} wildcard
// CHECK-NEXT: |-<<<NULL>>>
// CHECK-NEXT: |-<<<NULL>>>
// CHECK-NEXT: `-IntegerLiteral {{.*}} 'int' 0

// PRINT: return match (c) { .b(x) if x > 1 => x; .b(1 | 2) => 2; v @ .a => 3; _ => 0; };
// PRINT: return match (c; .a);
