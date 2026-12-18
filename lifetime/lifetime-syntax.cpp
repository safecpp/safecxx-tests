// Lifetime parameters on functions, function types and classes, lifetime
// arguments on borrows and class types ('/a', '/static', '/_'), where-clauses
// with outlives-constraints, and 'typename T+' template parameters.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DVALID -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT

#feature on safety

int g = 0;

// PRINT: auto get_x/(a, b)(const int ^/a x, const int ^/b y) safe -> const int ^/a {
auto get_x/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a {
  return x;
}

// PRINT: auto pick/(a)(int ^/a x, int ^/a y, bool first) safe -> int ^/a {
auto pick/(a)(int^/a x, int^/a y, bool first) safe -> int^/a {
  return first ? x : y;
}

// PRINT: void constrained/(a, b where a : b, b : static)(int ^/a x, int ^/b y);
void constrained/(a, b where a : b, b : static)(int^/a x, int^/b y);

// PRINT: void placeholder(int ^/_ p);
void placeholder(int^/_ p);

// PRINT: const int ^/static global_borrow = ^const g;
const int^/static global_borrow = ^const g;

// A class with a lifetime parameter, declared before it is defined.
// PRINT: template <class CharT> class basic_view/(a) {
template<class CharT>
class basic_view/(a);

template<class CharT>
class basic_view/(a) {
public:
  basic_view(const CharT^/a p) safe : p_(p) { }
  const CharT^/a get() const safe { return p_; }
  // A member function with its own lifetime parameter as well.
  bool same/(b)(const CharT^/b other) const safe { return *p_ == *other; }

private:
  const CharT^/a p_;
};

using view = basic_view<char>;

// Lifetime arguments on a class type, before a borrow declarator.
// PRINT: int view_len/(a)(view/a v) safe;
int view_len/(a)(view/a v) safe;
// PRINT: void view_borrow/(a, b)(view/a ^/b v) safe;
void view_borrow/(a, b)(view/a^/b v) safe;

// A function pointer parameter whose type has its own lifetime parameter and
// also refers to the enclosing function's.
// PRINT: void outer/(a)(int ^/a x, void (*cb)/(b)(int ^/b, int ^/a));
void outer/(a)(int^/a x, void (*cb)/(b)(int^/b, int^/a));

// Lifetime binder template parameters.
// PRINT: template <typename T> struct Box {
template<typename T+>
struct Box {
  T value;
};
template<class T+, class U+>
struct Pair {
  T first;
  U second;
};

// Ordinary uses of '/' are unaffected.
int divide(int x, int a) {
  int y = x/(a);
  return x / a + y/a;
}

#ifndef VALID

void undeclared(int^/x p);           // expected-error {{use of undeclared lifetime 'x'}}
void duplicate/(a, a)(int^/a p);     // expected-error {{lifetime parameter 'a' declared more than once}}
void reserved/(_)(int^ p);           // expected-error {{'_' cannot be the name of a lifetime parameter}}
void unknown/(a where a : b)(int^/a p); // expected-error {{'b' is not a lifetime parameter of this list}}

using Int = int;
void type_constraint/(where Int : static)(Int x); // expected-error {{outlives-constraint on 'Int' (aka 'int'), which is not a template type parameter}}

int/static no_params;                // expected-error {{lifetime arguments on type 'int', which has no lifetime parameters}}

struct Plain { int x; };
extern Plain/static plain;           // expected-error {{lifetime arguments on type 'Plain', which has no lifetime parameters}}

extern view/static/static too_many;  // expected-error {{too many lifetime arguments for class type 'view' (aka 'basic_view<char>') (expected at most 1)}}

class redeclared/(a);                // expected-note {{previous declaration is here}}
class redeclared/(b) { const int^/a p; };            // expected-error {{lifetime parameters of 'redeclared' differ from a previous declaration}}

// A class lifetime is not visible outside the class.
extern int^/a outside_class;         // expected-error {{use of undeclared lifetime 'a'}}

// A leading return type comes before the function's lifetime parameters.
int^/a leading/(a)(int^/a x);        // expected-error {{use of undeclared lifetime 'a'}}

#endif
