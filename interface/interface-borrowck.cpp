// Borrow checking through calls to interface methods: a borrow returned by
// an impl's method, by a default method and by 'impl<T, I>::f(x)' keeps its
// object borrowed, directly and in a template.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void f(int) safe;

interface IGet {
  const int^ first(const self^) safe;
  void reset(self^) safe;
  const int^ again(const self^) safe { return self.first(); }
};

struct Pair { int a; int b; };

impl Pair : IGet {
  const int^ first(const self^) safe override { return ^const self->a; }
  void reset(self^) safe override { self->a = 0; }
};

void ok(Pair p) safe {
  const int^ r = p.IGet::first();
  f(*r);
  mut p.IGet::reset();
}

void held(Pair p) safe {
  const int^ r = p.IGet::first(); // expected-note {{shared borrow of 'p' created here}}
  mut p.IGet::reset(); // expected-error {{cannot mutably borrow 'p' while it is borrowed}}
  f(*r); // expected-note {{borrow later used here, through 'r'}}
}

void held_default(Pair p) safe {
  const int^ r = p.IGet::again(); // expected-note {{shared borrow of 'p' created here}}
  mut p.IGet::reset(); // expected-error {{cannot mutably borrow 'p' while it is borrowed}}
  f(*r); // expected-note {{borrow later used here, through 'r'}}
}

void held_qualified(Pair p) safe {
  const int^ r = impl<Pair, IGet>::first(^const p); // expected-note {{shared borrow of 'p' created here}}
  int^ m = ^p.b; // expected-error {{cannot mutably borrow 'p.b' while it is borrowed}}
  *m = 1;
  f(*r); // expected-note {{borrow later used here, through 'r'}}
}

template<class T>
void generic(T t) safe {
  const int^ r = t.IGet::first(); // expected-note {{shared borrow of 't' created here}}
  mut t.IGet::reset(); // expected-error {{cannot mutably borrow 't' while it is borrowed}}
  f(*r); // expected-note {{borrow later used here, through 'r'}}
}
void use_generic(Pair p) safe { generic(rel p); } // expected-note {{in instantiation of}}
