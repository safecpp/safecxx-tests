// A class's lifetime parameter declared '= static' is '/static' where no
// lifetime is written in a data member or a return type. A function's
// parameter has a lifetime of its own there, and a local variable's is
// inferred. A member function can bound its lifetimes by those of its class.
// REQUIRES: safecxx, safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print -DPRINT %s | FileCheck %s

#feature on safety

// CHECK: class view/(b = static)
class view/(b = static) {
  const int^/b p_;
public:
  view/(a, where a: b)(const int^/a p) safe : p_(p) { }
  auto get(const self^) safe -> const int^/b { return self->p_; }
};

static const int one = 1;

#ifndef PRINT
view make_static() safe { return view(^const one); }
view make_wrong(const int^ p) safe { return view(p); } // expected-error {{lifetime may not live long enough: the lifetime of 'p' must outlive /static}}
auto make/(a)(const int^/a p) safe -> view/a { return view(p); }

// Elided from the parameter when asked.
view/_ make_elided(const int^ p) safe { return view(p); }

int parameter(view v) safe { return *v.get(); }
const int^/static keeps(view v) safe { return v.get(); } // expected-error {{must outlive /static}}

struct holder {
  view v;
};
struct open_holder/(a) {
  view/a v;
};

void local() safe {
  int n = 1;
  view v(^const n);
  view w = make(^const n);
  parameter(v);
  parameter(make(^const n));
  open_holder h{view(^const n)};
}

void escapes_member() safe {
  int n = 1;
  holder h{view(^const n)};
} // expected-error {{'n' goes out of scope while it is still borrowed}}

void outlived() safe {
  view v(^const one);
  {
    int n = 1;
    v = view(^const n);
  } // expected-error {{'n' goes out of scope while it is still borrowed}}
  parameter(v);
}

// Through a template argument.
template<class T+> struct wrap { T value; };
struct nested { wrap<view> w; };
wrap<view> make_wrap() safe { return wrap<view>{view(^const one)}; }
wrap<view> make_wrap_wrong(const int^ p) safe { return wrap<view>{view(p)}; } // expected-error {{must outlive /static}}
void escapes_nested() safe {
  int n = 1;
  nested h{wrap<view>{view(^const n)}};
} // expected-error {{'n' goes out of scope while it is still borrowed}}

// A template passes the lifetime of its argument on.
template<class T+> T pass(T t) safe { return rel t; }
void through_template() safe {
  int n = 1;
  view v = pass(view(^const n));
  parameter(v);
}

// The bound names the lifetime of the object the call is on.
template<class T+>
class slot/(b) {
  const T^/b p_;
public:
  slot(const T^/b p) safe : p_(p) { }
  void set/(a, where a: b)(self^, const T^/a p) safe { self->p_ = p; }
  void set_unbounded/(a)(self^, const T^/a p) safe { self->p_ = p; } // expected-error {{/a must outlive /b}}
  int get(const self^) safe requires(__is_same(T, int)) { return *self->p_; }
};
template class slot<int>; // expected-note {{in instantiation of member function 'slot<int>::set_unbounded' requested here}}

void bounded() safe {
  int n = 1;
  slot<int> s(^const n);
  {
    int m = 2;
    mut s.set(^const m);
  } // expected-error {{'m' goes out of scope while it is still borrowed}}
  s.get();
}

void function_default/(a = static)(const int^/a p) safe; // expected-error {{only a lifetime parameter of a class can have a default, which must be 'static'}}
struct wrong_default/(a, b = a) { // expected-error {{only a lifetime parameter of a class can have a default, which must be 'static'}}
  const int^/a p;
  const int^/b q;
};

class redeclared/(a = static);
class redeclared/(a) { const int^/a p; }; // expected-error {{lifetime parameters}} expected-note@-1 {{}}
#endif
