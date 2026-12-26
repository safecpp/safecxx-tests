// A borrow of what a closure holds by value can't outlive the closure, as a
// borrow of a member can't outlive the object in a member function (Rust's
// "captured variable cannot escape"), and a captured borrow keeps the
// lifetime it was captured with.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct pair { int x, y; };
struct owner { int v; const int^ get(const self^) safe { return ^self->v; } };

void to_static() safe {
  auto f = [k = 5]() safe -> const int^/static { return ^const k; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive /static}}
}

void deduced() safe {
  auto f = [k = 5]() safe { return ^const k; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

void by_parameter() safe {
  auto f = [k = 5](const int^ x) safe -> const int^ { return ^const k; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

void copied() safe {
  int k = 5;
  auto f = [k]() safe { return ^const k; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

// Two calls would give two mutable borrows of one object.
void mutably() safe {
  auto f = [k = 5]() mutable safe { return ^k; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

void member() safe {
  auto f = [p = pair{1, 2}]() safe { return ^const p.y; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

void through_call() safe {
  auto f = [o = owner{1}]() safe { return o.get(); }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

// A mutable borrow can only be used through the closure that holds it.
void reborrowed() safe {
  int n = 0;
  auto f = [p = ^n]() mutable safe { return ^*p; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
}

void longer() safe {
  int n = 0;
  const int^ r = ^const n; // expected-note {{shared borrow of 'n' created here}}
  auto f = [r]() safe -> const int^/static { return r; };
} // expected-error {{'n' goes out of scope while it is still borrowed}}

auto longer_named/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a {
  auto f = [y]() safe -> const int^/a { return y; }; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
  return f();
}

void nested() safe {
  auto f = [k = 5]() safe {
    auto g = [p = ^const k]() safe { return p; }; // expected-error {{lifetime may not live long enough: the lifetime of the closure must outlive the lifetime of the return value}}
    return g();
  };
}

// What is not part of the closure can be given out.
int accepted() safe {
  static const int s = 3;
  int n = 1;
  const int^ r = ^const n;
  auto copy_out = [r]() safe { return r; };
  auto behind = [r]() safe { return ^*r; };
  auto global = [k = 5]() safe -> const int^/static { return ^const s; };
  auto inside = [k = 5]() safe { const int^ p = ^const k; return *p; };
  auto argument = [k = 5](const int^ x) safe -> const int^ { return x; };
  return *copy_out() + *behind() + *global() + inside() + *argument(r);
}
