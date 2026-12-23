// Forms that MIGRATION_FRICTION.md records as awkward to port and that work.
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety
#include <std2.h>

void effect() safe;

// A leading-dot operand of '?:' takes its type from the other operand.
std2::optional<int> cond(bool b, std2::optional<int> o) safe {
  std2::optional<int> x = b ? std2::optional<int>(.some(1)) : .none;
  std2::optional<int> y = b ? .some(2) : rel o;
  return b ? rel x : rel y;
}
template <class T> std2::optional<T> cond_in_template(bool b, T t) safe {
  return b ? std2::optional<T>(.some(rel t)) : .none;
}
std2::optional<int> instantiated() safe { return cond_in_template(true, 1); }
void cond_wrong(bool b, std2::optional<int> o) safe {
  auto x = b ? rel o : .nothing; // expected-error {{'nothing'}}
}

// A comma in parentheses makes a tuple, which can't hold a void value.
int comma() safe {
  return (effect(), 1); // expected-error {{a comma in parentheses makes a tuple, and a tuple element cannot have void type 'void'}} expected-note {{for the comma operator, remove the parentheses}}
}
int comma_operator() safe { return effect(), 1; }

// A lambda converts to a function pointer; its type keeps 'safe'.
int through_pointer() safe {
  int (*f)(int) safe = [](int x) safe { return x + 1; };
  return f(1);
}
int unsafe_pointer() safe {
  int (*f)(int) = [](int x) { return x + 1; };
  return f(1); // expected-error {{is unsafe in a safe context}} expected-note {{'unsafe' block}}
}

// A literal 0 is a box's value.
void boxes() safe {
  std2::box<unsigned> a(0);
  std2::box<unsigned long> b(0);
  std2::box c(5);
}
void box_of_pointer(int* p) { std2::box<int> b(p); std2::box<int> c(new int(3)); }

// subslice of an array.
int part() safe {
  const [int; 4] a{1, 2, 3, 4};
  [int; 4] b{1, 2, 3, 4};
  const [int; dyn]^ s = std2::subslice(^const a, 1, 3);
  const [int; dyn]^ t = std2::subslice<const int>(^const a, 1, 3);
  [int; dyn]^ m = std2::subslice(^b, 1, 3);
  mut m[0] = 9;
  return s[0] + t[0];
}
auto escapes/(a)(const int^/a) safe -> const [int; dyn]^/a {
  const [int; 4] a{1, 2, 3, 4};
  return std2::subslice(^const a, 1, 3); // expected-error {{'a' goes out of scope while it is still borrowed}} expected-note 0+ {{}}
}

// Sorting a shared slice is reported at the call.
void sorts(const [int; dyn]^ s, [int; dyn]^ m) safe {
  std2::sort(m);
  std2::sort(s);        // expected-error {{no matching function for call to 'sort'}}
  std2::reverse(s);     // expected-error {{no matching function for call to 'reverse'}}
  std2::rotate(s, 1);   // expected-error {{no matching function for call to 'rotate'}}
  std2::stable_sort(s); // expected-error {{no matching function for call to 'stable_sort'}}
  // expected-note@*:* 4 {{constraints not satisfied}} expected-note@*:* 4 {{does not satisfy 'mutable_element'}}
  // expected-note@*:* 4 {{evaluated to false}} expected-note@*:* 2 {{requires 2 arguments, but 1 was provided}}
}

// A safe function template can be instantiated explicitly.
template <class T> void generic(T^ x) safe { }
template void generic<int>(int^) safe;
