// Borrows formed by the mutable context are checked like explicit '^'
// borrows: they conflict with other live borrows of the same place.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct V {
  int n;
  void set(self^, int v) safe { self->n = v; }
  auto at/(a)(const self^/a, int i) safe -> const int^/a;
};

void exclusivity(V a) safe {
  const int^ r = a.at(0);         // expected-note {{shared borrow of 'a' created here}}
  mut a.set(1);                   // expected-error {{cannot mutably borrow 'a' while it is borrowed}}
  int y = *r;                     // expected-note {{borrow later used here, through 'r'}}
}

void twice(int x) safe {
  int^ p = mut x;                 // expected-note {{mutable borrow of 'x' created here}}
  int^ q = mut x;                 // expected-error {{cannot mutably borrow 'x' while it is mutably borrowed}}
  *p = 1;                         // expected-note {{borrow later used here, through 'p'}}
}

void sequential(int x, V a) safe {
  int^ p = mut x;
  *p = 1;
  int^ q = mut x;
  *q = 2;
  mut a.set(1);
  mut a.set(2);
}
