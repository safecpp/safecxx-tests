// Borrow checking of 'dyn I': the object stays borrowed while a borrow of its
// 'dyn I' is used, and what the object itself borrows outlives the lifetime of
// the 'dyn' type.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note %s

#feature on safety

interface get {
  int value(const self^) safe;
  void set(self^, int v) safe;
  const int^ field(const self^) safe;
};
struct A { int x; };
impl A : get {
  int value(const self^) safe override { return self->x; }
  void set(self^, int v) safe override { self->x = v; }
  const int^ field(const self^) safe override { return ^const self->x; }
};
struct Holder/(a) { const int^/a p; };
impl Holder : get {
  int value(const self^) safe override { return *self->p; }
  void set(self^, int v) safe override {}
  const int^ field(const self^) safe override { return ^const *self->p; }
};

void held(A a) safe {
  const dyn get^ p = ^const a;
  a.x = 1; // expected-error {{cannot write to 'a.x' while it is borrowed}}
  p->value();
}

void held_result(A a) safe {
  const dyn get^ p = ^const a;
  const int^ r = p->field();
  a.x = 1; // expected-error {{cannot write to 'a.x' while it is borrowed}}
  int v = *r;
}

void released(A a) safe {
  const dyn get^ p = ^const a;
  p->value();
  a.x = 1;
}

void two_mutable(A a) safe {
  dyn get^ p = ^a;
  dyn get^ q = ^a; // expected-error {{cannot mutably borrow 'a' while it is mutably borrowed}}
  mut p->set(1);
  mut q->set(1);
}

auto dangling/(a)(const int^/a x) safe -> const dyn get^/a {
  A a{1};
  return ^const a; // expected-error {{'a' goes out of scope while it is still borrowed}}
}

// What the object borrows is a lifetime of the 'dyn' type.
void hidden() safe {
  int x = 1;
  Holder h{^const x};
  const dyn get^ p = ^const h;
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  p->value();
}

auto named/(a)(const Holder/a^/a h) safe -> const dyn get/a^/a { return h; }

// Left out of a result it means '/static'.
auto is_static/(a)(const Holder/a^/a h) safe -> const dyn get^/a {
  return h; // expected-error {{}}
}
auto no_borrows/(a)(const A^/a a) safe -> const dyn get^/a { return a; }

struct Member/(a) { const dyn get^/a p; };
auto make_member/(a)(const Holder/a^/a h) safe -> Member/a {
  return Member{h}; // expected-error {{}}
}

// A longer bound converts to a shorter one through a shared borrow only.
auto shorten/(a, b, where a: b)(const dyn get/a^/b p) safe
    -> const dyn get/b^/b { return p; }
auto shorten_mut/(a, b, where a: b)(dyn get/a^/b p) safe -> dyn get/b^/b {
  return p; // expected-error {{}}
}
