// Each member of a tuple has the lifetimes of its own type, not those of all
// of the members, and an element of an array those of the element type.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void use(const int^ p) safe;

// Accepted.
auto second/(a, b)((const int^/a, const int^/b) t) safe -> const int^/b { return t.1; }
auto first/(a, b)((const int^/a, const int^/b) t) safe -> const int^/a { return t.0; }
auto third/(a, b, c)((const int^/a, int, const long^/b, const int^/c) t) safe -> const int^/c { return t.3; }
auto through/(a, b)(const (const int^/a, const int^/b)^ t) safe -> const int^/b { return t->1; }
auto nested/(a, b, c)(((const int^/a, const int^/b), const int^/c) t) safe -> const int^/b { return t.0.1; }
auto after_nested/(a, b, c)(((const int^/a, const int^/b), const int^/c) t) safe -> const int^/c { return t.1; }
auto element/(a, b)(const [(const int^/a, const int^/b); 2]^ t) safe -> const int^/b { return (*t)[1].1; }
auto local/(a, b)(const int^/a x, const int^/b y) safe -> const int^/b {
  auto t = (x, y);
  return t.1;
}
auto returned/(a, b, c, d where a : c, b : d)(const int^/a x, const int^/b y) safe
    -> (const int^/c, const int^/d) { return (x, y); }

// Members with different lifetimes fit a parameter that gives them one.
void same/(a)((int^/a, int^/a) t) safe { }
void to_same/(a, b)((int^/a, int^/b) t) safe { same(rel t); }
void locals_to_same() safe {
  int i = 1, j = 2;
  auto t = (^i, ^j);
  same(rel t);
  i = 3;
  j = 4;
}

// The wrong one is an error.
auto wrong/(a, b)((const int^/a, const int^/b) t) safe -> const int^/b { return t.0; } // expected-error {{lifetime may not live long enough: /a must outlive /b}} expected-note {{'a : b'}}
auto wrong_after/(a, b, c)(((const int^/a, const int^/b), const int^/c) t) safe -> const int^/c { return t.0.1; } // expected-error {{/b must outlive /c}} expected-note {{'b : c'}}
auto wrong_element/(a, b)(const [(const int^/a, const int^/b); 2]^ t) safe -> const int^/b { return (*t)[1].0; } // expected-error {{/a must outlive /b}} expected-note {{'a : b'}}

// Only what a member borrows stays borrowed through it.
void members() safe {
  int i = 1, j = 2;
  auto t = (^const i, ^const j); // expected-note {{shared borrow of 'j' created here}}
  const int^ y = t.1;
  i = 3;
  j = 4;    // expected-error {{cannot write to 'j' while it is borrowed}}
  use(y);   // expected-note {{borrow later used here}}
}
