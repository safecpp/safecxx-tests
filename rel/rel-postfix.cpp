// 'x rel.f()' relocates x into the object of the member access, as
// '(rel x).f()' does: a member function taking 'self' by value consumes it,
// and x is uninitialized afterwards.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s \
// RUN:   | FileCheck %s

#feature on safety

struct Thread {
  int id;
  void join(self) safe;
  int get(const self^) safe;
};

struct Pair {
  Thread a, b;
};

// CHECK-LABEL: void consume(Thread t, Pair p)
// CHECK-NEXT: join(rel t);
// CHECK-NEXT: join(rel p.a);
void consume(Thread t, Pair p) safe {
  t rel.join();
  p.a rel.join();
  int id = p.b.get();
}

void use_after(Thread t) safe {
  t rel.join(); // expected-note {{'t' relocated here}}
  t rel.join(); // expected-error {{cannot use 't' of type 'Thread' after it was relocated}}
}
