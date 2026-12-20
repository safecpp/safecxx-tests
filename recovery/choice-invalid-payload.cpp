// An alternative whose payload is a class with an invalid definition is
// invalid, so the choice's storage never holds it and its layout is never
// asked for. The payload's own error is the only one.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: error: a type specifier is required for all declarations
// CHECK: {{[0-9]+ errors? generated}}
struct A {
  cpy;
};

#feature on safety

choice opt { default none, some(A) };

template<class T>
choice topt { default none, some(T) };

void g() {
  opt x;
  topt<A> y;
}
