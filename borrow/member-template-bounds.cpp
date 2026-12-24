// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++2c -fsyntax-only -Xclang -verify %s

#feature on safety

// The bounds in a where clause hold for the members of a class template: for
// the parameters of a member template, which are renumbered when the class is
// instantiated, and for the class's own, which are replaced.

template<class T+>
struct A {
  T t;
  template<class F+> static void st/(where F: static)(F f) safe { }
  template<class F+> void mem/(where F: static)(self^, F f) safe { }
  template<class... Fs+> void pack/(where Fs...: static)(self^, Fs... fs) safe { }
  template<class U+> void needs_t/(where U: T)(self^, U u) safe { }
  template<class U> void own/(where T: static)(self^, U u) safe { }
  void plain/(where T: static)(self^, T x) safe { }
};

struct B {
  template<class F+> explicit B/(where F: static)(F f) safe { }
};
template<class T>
struct C {
  template<class F+> explicit C/(where F: static)(F f) safe { }
};

void non_template() safe {
  int n = 0;
  B b(^const n);
} // expected-error {{'n' goes out of scope while it is still borrowed}} expected-note@* 0+{{}}
void constructor() safe {
  int n = 0;
  C<int> c(^const n);
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void closure() safe {
  int n = 0;
  C<int> c([k = ^const n]() safe { });
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void static_member() safe {
  int n = 0;
  A<int>::st(^const n);
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void member(A<int> a) safe {
  int n = 0;
  mut a.mem(^const n);
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void member_pack(A<int> a) safe {
  int n = 0;
  mut a.pack(1, ^const n);
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void class_parameter() safe {
  int n = 0;
  A<const int^> a{^const n};
  mut a.own(1);
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void class_parameter_plain() safe {
  int n = 0;
  A<const int^> a{^const n};
  mut a.plain(^const n);
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void both/(a)(A<const int^/static>^ s, const int^/a n) safe {
  mut s.needs_t(n); // expected-error {{lifetime may not live long enough}} expected-note@* 0+{{}}
}

// The same on class templates: packs, member templates and member classes.
template<class... Fs+> struct P/(where Fs...: static) { (Fs...,) f; };
template<class T+>
struct O {
  template<class F+> struct I/(where F: static) { F f; };
  struct N/(where T: static) { T f; };
  template<class U> struct R/(a) { const U^/a p; };
};
void class_pack() safe {
  int n = 0;
  P<int, const int^> p{(1, ^const n)};
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void nested_template() safe {
  int n = 0;
  O<int>::I<const int^> i{^const n};
} // expected-error {{'n' goes out of scope while it is still borrowed}}
void nested_class() safe {
  int n = 0;
  O<const int^>::N i{^const n};
} // expected-error {{'n' goes out of scope while it is still borrowed}}
int named_lifetime/(a)(O<int>::R<int>/a r) safe { return *r.p; }

void good(const int^/static s) safe {
  int n = 0;
  B b(s);
  C<int> c(s);
  A<int>::st(s);
  A<const int^> a{s};
  mut a.mem(s);
  mut a.pack(1, s);
  mut a.own(^const n);
  mut a.plain(s);
  mut a.needs_t(s);
  P<int, const int^> p{(1, s)};
  O<int>::I<const int^> i{s};
  O<const int^>::N m{s};
  O<int>::R<int> r{^const n};
}
