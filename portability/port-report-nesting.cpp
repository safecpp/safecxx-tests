// -fsafecxx-port-report on types built from repeated template arguments:
// their spellings grow exponentially, so a callee is named by its template
// and a Rust type spelling is cut short with '?'.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t/report.json %s
// RUN: FileCheck %s --input-file=%t/report.json

#feature on safety

template<typename... Ts>
struct Foo {
  Foo() safe {}
};

#define STAMP(thiz, prev) using thiz = Foo< \
  prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, \
  prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, \
  prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, prev, prev>;
STAMP(A, int);
STAMP(B, A);
STAMP(C, B);
STAMP(D, C);
STAMP(E, D);
STAMP(F, E);
STAMP(G, F);
STAMP(H, G);
STAMP(I, H);
STAMP(J, I);

void take(J j) safe;

void make() safe {
  J j { };
}

// CHECK:        "name": "take",
// CHECK:            "type": "J",
// CHECK-NEXT:       "rust": "Foo<{{.*}}?{{.*}}>",
// CHECK:        "name": "make",
// CHECK:        "calls": [
// CHECK-NEXT:     {
// CHECK-NEXT:       "name": "Foo::Foo<Ts...>",
