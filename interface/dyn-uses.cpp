// 'dyn I' in templates, references, captures and expressions: what needs the
// size of the object is an error, at instantiation too, and the rest works.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note %s

#feature on safety

interface get {
  int value(const self^) safe;
  void set(self^, int v) safe;
};
struct A { int x; };
impl A : get {
  int value(const self^) safe override { return self->x; }
  void set(self^, int v) safe override { self->x = v; }
};

template<class T> void kill(T* p) { p->~T(); } // expected-error {{the size of 'dyn get' isn't known}}
template<class T> void del(T* p) { delete p; } // expected-error {{the size of 'dyn get' isn't known}}
template<class T> void make() { new T; }       // expected-error {{the size of 'dyn get' isn't known}}
template<class T> void var(T* p) { T t = *p; } // expected-error {{the size of 'dyn get' isn't known}}
template<class T> int size() { return sizeof(T); } // expected-error {{the size of 'dyn get' isn't known}}

void instantiations(dyn get* q) {
  kill(q); // expected-note {{in instantiation of}}
  del(q); // expected-note {{in instantiation of}}
  make<dyn get>(); // expected-note {{in instantiation of}}
  var(q); // expected-note {{in instantiation of}}
  size<dyn get>(); // expected-note {{in instantiation of}}
}

void sizes(dyn get* q, dyn get* r) {
  int al = alignof(dyn get); // expected-error {{the size of 'dyn get' isn't known}}
  q + 1; // expected-error {{the size of 'dyn get' isn't known}}
  q[0]; // expected-error {{the size of 'dyn get' isn't known}}
  q - r; // expected-error {{the size of 'dyn get' isn't known}}
  q++; // expected-error {{the size of 'dyn get' isn't known}}
  auto copy = *q; // expected-error {{the size of 'dyn get' isn't known}}
}
struct B : dyn get {}; // expected-error {{expected class name}}

// These are fine.
int by_reference(const dyn get& r) { return r.value(); }
using D = dyn get;
int by_alias(const D^ d) safe { return d->value(); }
template<class T> struct W { const T* p; };
W<dyn get> w;
void works(dyn get* q, dyn get* r, const dyn get^ b) {
  (*q).value();
  by_reference(*q);
  const dyn get& ref = *q;
  bool less = q < r;
  const dyn get* both[2] = {q, r};
  auto f = [b] { return b->value(); };
  dyn get^ m = ^*q;
  mut m->set(3);
}
int choose(bool c, const A^ a) safe {
  const dyn get^ r = a;
  if (c) r = a;
  return r->value();
}
