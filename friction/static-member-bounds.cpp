// A static member function may rely on the class's where-clause, as a member
// function with an object does, and its callers have to meet it.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct Foo/(a, b where b : a) {
  const int^/a x;
  const int^/b y;
  static auto shorten(const int^/b p) safe -> const int^/a { return p; }
  static auto lengthen(const int^/a p) safe -> const int^/b { return p; } // expected-error {{lifetime may not live long enough: /a must outlive /b}}
};

// Calling it with lifetimes the class doesn't allow is an error. (For a pointer
// to it, see borrow/call-implied-bounds.cpp.)
auto direct/(s, l)(const int^/s p) safe -> const int^/l { // expected-note 0+ {{}}
  return Foo::shorten(p); // expected-error {{lifetime may not live long enough}}
}
