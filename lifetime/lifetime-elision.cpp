// Lifetime elision: unbound lifetimes on parameter types get invented lifetime
// parameters; unbound lifetimes on the return type get the function's only
// lifetime parameter, or are an error. Elision of a dependent signature waits
// for template instantiation, and a deduced return type is elided when it is
// deduced.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - %s | FileCheck %s --check-prefix=CODEGEN

#feature on safety

class view/(a) { const int^/a p; };

// Each unbound parameter lifetime, and each '/_', is a new parameter.
static_assert(__is_same(void(int^, int^), void/(a, b)(int^/a, int^/b)));
static_assert(__is_same(void(int^/_, int^), void/(a, b)(int^/a, int^/b)));
static_assert(__is_same(void/(a)(int^/a, int^), void/(a, b)(int^/a, int^/b)));
static_assert(!__is_same(void(int^, int^), void/(a)(int^/a, int^/a)));
static_assert(__is_same(void(view), void/(a)(view/a)));
static_assert(__is_same(void(const int^ ^), void/(a, b)(const int^/b ^/a)));

// The return type gets the only lifetime parameter.
static_assert(__is_same(int^(int^), auto/(a)(int^/a) -> int^/a));
static_assert(__is_same(view(const int^, int), auto/(a)(const int^/a, int) -> view/a));
static_assert(__is_same(int^/_(int^), auto/(a)(int^/a) -> int^/a));
static_assert(__is_same(auto/(a)(int^/a, int^/static) -> int^,
                        auto/(a)(int^/a, int^/static) -> int^/a));
// A return type with explicit lifetimes needs no elision.
static_assert(__is_same(int^/static(int^, int^),
                        auto/(a, b)(int^/a, int^/b) -> int^/static));

// A nested function type has its own elided lifetimes.
static_assert(__is_same(void(void (*)(int^)), void(void (*)/(a)(int^/a))));

// A function type with no lifetime parameters of its own that names an
// enclosing function's lifetime becomes a binder when elision invents one.
void outer/(a)(int^/a x) {
  void (*p)(int^/a, int^) = nullptr;
  void (*q)/(b)(int^/a, int^/b) = nullptr;
  static_assert(__is_same(decltype(p), decltype(q)));
}

// Elided lifetimes aren't printed.
#ifdef ERRORS
int printed = (void (*)(int^, int^))nullptr; // expected-error {{cannot initialize a variable of type 'int' with an rvalue of type 'void (*)(int ^, int ^)'}}
#endif

// Deduced return types.
auto deduced(int^ x) { return x; }
static_assert(__is_same(decltype(deduced), auto/(a)(int^/a) -> int^/a));

// Templates: elision applies to the instantiated signature.
template<typename T> T id(T x) { return x; }
static_assert(__is_same(decltype(id<int^>), auto/(a)(int^/a) -> int^/a));
int^ (*pid)(int^) = id<int^>;
template<typename T> void second(T, int^);
static_assert(__is_same(decltype(second<int>), void/(a)(int, int^/a)));
static_assert(__is_same(decltype(second<int^>), void/(a, b)(int^/a, int^/b)));

#ifdef ERRORS
int^ none();                         // expected-error {{cannot infer the lifetime of the return type: the function has no lifetime parameters}} expected-note {{consider introducing a named lifetime parameter 'a'}}
int^ two(int^ x, int^ y);            // expected-error {{cannot infer the lifetime of the return type: the function has 2 lifetime parameters}} expected-note {{consider introducing a named lifetime parameter 'a'}}
int^/_ two_placeholder(int^, int^);  // expected-error {{cannot infer the lifetime of the return type: the function has 2 lifetime parameters}}
using F = view(int^, int^);          // expected-error {{cannot infer the lifetime of the return type: the function has 2 lifetime parameters}}
auto deduced2(int^ x, int^ y) {
  return x;                          // expected-error {{cannot infer the lifetime of the return type: the function has 2 lifetime parameters}}
}
#endif

// Elided lifetimes are mangled like declared ones.
// CODEGEN-DAG: define {{.*}}@_Z4takePU12lt2_f0x0f0x1FvU6borrowiS_E(
void take(void (*)(int^, int^)) {}
