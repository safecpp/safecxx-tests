// __rel_read gives the object a pointer points to, each lifetime in its own
// place, and __rel_write puts one there. So std2::replace and what is built
// on it, such as optional::take, work for a type with several lifetimes.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Two/(a, b) { const int^/a x; const int^/b y; };

// Accepted.
void tuple/(a, b)(std2::optional<(const int^/a, const int^/b)>^ o) safe {
  std2::optional<(const int^/a, const int^/b)> t = mut o.take();
}
void replaced/(a, b)((const int^/a, const int^/b)^ o, (const int^/a, const int^/b) n) safe {
  (const int^/a, const int^/b) t = std2::replace(o, n);
}
void swapped/(a, b)((const int^/a, const int^/b)^ x, (const int^/a, const int^/b)^ y) safe {
  std2::swap(x, y);
}
void named(std2::optional<Two>^ o) safe { auto t = mut o.take(); }
auto second/(a, b)(std2::optional<(const int^/a, const int^/b)>^ o, const int^/b other) safe -> const int^/b {
  return match (mut o.take()) -> const int^/b {
    .some(t) => t.1;
    .none => other;
  };
}

// The lifetimes stay apart: the first is not the second.
auto mixed/(a, b)(std2::optional<(const int^/a, const int^/b)>^ o, const int^/b other) safe -> const int^/b { // expected-note {{outlives-constraint 'a : b'}}
  return match (mut o.take()) -> const int^/b { // expected-error {{lifetime may not live long enough: /a must outlive /b}}
    .some(t) => t.0;
    .none => other;
  };
}

// What was borrowed stays borrowed while the value taken is used.
void taken() safe {
  int i = 1, j = 2;
  std2::optional<(const int^, const int^)> o = .some((^const i, ^const j)); // expected-note {{shared borrow of 'i' created here}}
  auto t = mut o.take();
  i = 3; // expected-error {{cannot write to 'i' while it is borrowed}}
  match (t) { .some(p) => (void)*p.0; .none => void(); }; // expected-note {{borrow later used here, through 't'}}
}

// A write through the builtin must fit the lifetime of the place.
void write/(a, b)(const int^/a^ to, const int^/b from) { // expected-note {{outlives-constraint 'b : a'}}
  unsafe { __rel_write(addr *to, from); } // expected-error {{lifetime may not live long enough}}
}
void write_same/(a)(const int^/a^ to, const int^/a from) {
  unsafe { __rel_write(addr *to, from); }
}
