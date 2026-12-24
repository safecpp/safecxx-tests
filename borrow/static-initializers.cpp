// The initializers of variables with static storage duration are borrow-checked
// as function bodies are, at namespace scope, in a class and in a function,
// and so is a default argument whose type has lifetimes: it must be good for
// /static, since the calls that use it may keep the borrow.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

auto same/(a)(const std2::string^/a s) safe -> const std2::string^/a { return s; }
static const std2::string shared{};

const std2::string^/static const g1 = same(^const std2::string("x")); // expected-error {{cannot drop a temporary while it is borrowed}}
const std2::string_view/static g2 = std2::string("x").str(); // expected-error {{cannot drop a temporary while it is borrowed}}
struct S { static inline const std2::string^/static const m = same(^const std2::string("x")); }; // expected-error {{cannot drop a temporary while it is borrowed}}
template<class T> const T^/static const variable = same(^const T("x")); // expected-error {{cannot drop a temporary while it is borrowed}}
template<class T> struct C { static const T^/static const m; };
template<class T> const T^/static const C<T>::m = same(^const T("x")); // expected-error {{cannot drop a temporary while it is borrowed}}

void in_function() safe {
  static const std2::string^/static const s = same(^const std2::string("x")); // expected-error {{cannot drop a temporary while it is borrowed}}
  std2::string local("l");
  static const std2::string^/static const l = ^const local; // expected-error@+4 {{'local'}}
  unsafe { (void)*variable<std2::string>; }
  unsafe { (void)*C<std2::string>::m; }
  int unset;
}

void uninitialized() safe {
  int n;
  static const int s = n; // expected-error {{'n'}}
}

void f1(const std2::string^ s = same(^const std2::string("x"))) safe; // expected-error {{cannot drop a temporary while it is borrowed}}
template<class T> void f2(T t, const T^ s = same(^const T("x"))) safe { } // expected-error {{cannot drop a temporary while it is borrowed}}
void calls() safe { f2(std2::string("y")); }

// Accepted.
const std2::string^/static const ok1 = same(^const shared);
const std2::string^/static const ok2 = ^const shared;
const std2::string_view/static ok3 = "text";
static const std2::vector<int> ok4 { 1, 2, 3 };
static const int ok5 = (int)same(^const std2::string("x"))->size();
void f3(const std2::string^ s = ^const shared, std2::string_view v = "text", int n = 1) safe;
int loop() safe {
  int n = 0;
  const std2::string^/static last = ^const shared;
  for (int i = 0; i < 3; ++i) {
    static const std2::string once("once");
    static const int five = 5;
    const int^/static p = ^const five;
    last = ^const once;
    n += *p;
  }
  f3();
  return n + (int)last->size();
}
