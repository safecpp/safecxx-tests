// -Wunused-lifetime: a lifetime parameter that neither the function's
// signature nor its body uses, with a fix that removes it.
// REQUIRES: safecxx, filecheck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Wno-unused-lifetime -Werror %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Werror -fdiagnostics-parseable-fixits %s 2>&1 | %filecheck %s

#feature on safety

auto last/(a, b)(const int^/a x, const int^/a y) safe -> const int^/a { return y; } // expected-warning {{lifetime parameter 'b' of the function isn't used}}
// CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:12-[[@LINE-1]]:15}:""
auto first/(a, b)(const int^/b x) safe -> const int^/b { return x; } // expected-warning {{lifetime parameter 'a' of the function isn't used}}
// CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:13-[[@LINE-1]]:16}:""
void only/(a)(int x) safe; // expected-warning {{lifetime parameter 'a' of the function isn't used}}
// CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:10-[[@LINE-1]]:14}:""
void both/(a, b)(int x) safe; // expected-warning {{'a' of the function isn't used}} expected-warning {{'b' of the function isn't used}}

struct S/(c) {
  const int^/c p;
  auto get/(a)(const self^) safe -> const int^/c { return self->p; } // expected-warning {{'a' of the function isn't used}}
  auto self_only/(a)(const self^/a) safe -> const int^/a { return self->p; }
};

// Each of these is a use.
auto in_result/(a)() safe -> const int^/a;
auto in_class/(a)(S/a s) safe -> int;
auto bound/(a, b, where b : a)(const int^/a x) safe -> int;
template<class F> void type_bound/(a, where F : a)(F f) safe;
template<class T> void in_template/(a, b)(T^/a x, const T^/b y) safe;
template<class T> void not_in_template/(a, b)(T^/a x) safe; // expected-warning {{'b' of the function isn't used}}
using fn = void/(a)(const int^/a) safe;
using unused_fn = void/(a)(const int^) safe; // expected-warning {{'a' of the function isn't used}}
void nested/(a)(void (*f)(const int^/a) safe) safe;

void instantiate(int^ x, const int^ y) safe { in_template(x, y); not_in_template(^*x); }
template<class T> void not_in_template2/(a)(T x) safe {} // expected-warning {{'a' of the function isn't used}}
void once() safe { not_in_template2(1); not_in_template2(1.0); }

// The body can use one too.
void in_body/(a)(int x) safe { const int^/a p = ^const x; }
struct Member {
  void in_body/(a, b)(int x) safe { const int^/a p = ^const x; } // expected-warning {{'b' of the function isn't used}}
  void outside/(a)(int x) safe;
};
void Member::outside/(a)(int x) safe { const int^/a p = ^const x; }
void in_closure/(a)() safe { auto c = [](const int^/a x) safe {}; }
template<class T> void body_template/(a)(T x) safe { const T^/a p = ^const x; }
void use_it() safe { body_template(1); }
