// Diagnostics that name the kind of a tag ('struct', 'class', ...) also
// name 'choice'.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: error: no choice named 'w' in the global namespace
// CHECK: error: no choice named 'w' in 'S'
// CHECK: error: forward declaration of choice cannot have a nested name specifier
// CHECK: {{[0-9]+ errors? generated}}
#feature on safety

struct S { };

choice ::w *p;
choice S::w *q;
choice ::w;
