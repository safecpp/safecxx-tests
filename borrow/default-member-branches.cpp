// A default member initializer is checked in the constructor that uses it, the
// operands of a conditional operator and the arms of a match in it as well.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

class plain/(a, b) {
  const int^/a p;
  const int^/b r;
  const int^/a q = r;
public:
  plain(const int^/a v, const int^/b w) safe : p(v), r(w) {} // expected-error@-2 {{lifetime may not live long enough: /b must outlive /a}}
};

class conditional/(a, b) {
  const int^/a p;
  const int^/b r;
  bool c;
  const int^/a q = c ? r : r; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
  const int^/a ok = c ? p : p;
public:
  conditional(const int^/a v, const int^/b w, bool d) safe
      : p(v), r(w), c(d) {}
};

class arms/(a, b) {
  const int^/a p;
  const int^/b r;
  int n;
  const int^/a q = match (n) { 1 => p; _ => r; }; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
  const int^/a ok = match (n) { 1 => p; _ => p; };
public:
  arms(const int^/a v, const int^/b w, int m) safe : p(v), r(w), n(m) {}
};

class itself/(a) {
  int x;
  bool c;
  const int^/a q = c ? ^const x : ^const x; // expected-error {{lifetime may not live long enough}}
public:
  itself(bool d) safe : x(1), c(d) {}
};
