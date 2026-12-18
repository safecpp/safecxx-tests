// When the destruction of an object at the end of its scope counts as a use
// of the borrows it holds. It does not when the object certainly holds no
// value by then (it was destroyed with 'drp' or relocated on every path),
// and a trivial assignment to a variable replaces its value without reading
// the old one, so the borrows of the old value end there.
// Found by the differential test against rustc (test/tools/borrow-diff.py).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct D/(a) { const int^/a p; ~D() safe {} };
void take(D d) safe;

int dropped_early() safe {
  int x = 1;
  D d{^const x};
  drp d;
  mut x = 2;
  return x;
}

int relocated() safe {
  int x = 1;
  D d{^const x};
  D e = rel d;
  drp e;
  mut x = 2;
  return x;
}

int dropped_on_one_path(bool c) safe {
  int x = 1;
  D d{^const x}; // expected-note {{shared borrow of 'x' created here}}
  if (c) { drp d; }
  mut x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return x; // expected-note {{borrow later used here, through 'd'}}
}

int given_a_value_again() safe {
  int x = 1;
  int y = 2;
  D d{^const x};
  drp d;
  d = D{^const y}; // expected-note {{shared borrow of 'y' created here}}
  mut x = 3;
  mut y = 4; // expected-error {{cannot write to 'y' while it is borrowed}}
  return x; // expected-note {{borrow later used here, through 'd'}}
}

// A trivial assignment ends the borrows of the value it replaces.
int optional_reassigned() safe {
  int x = 1;
  int y = 2;
  std2::optional<const int^> o = .some(^const x);
  o = .some(^const y); // expected-note {{shared borrow of 'y' created here}}
  mut x = 3;
  mut y = 4; // expected-error {{cannot write to 'y' while it is borrowed}}
  return match (o) -> int { .some(r) => *r; .none => 0; }; // expected-note {{borrow later used here}}
}

int optional_cleared_in_loop(bool c) safe {
  int x = 1;
  std2::optional<const int^> o = .some(^const x);
  while (c) {
    int^ m = ^mut x;
    *m = 2;
    o = .none;
    c = false;
  }
  return x;
}

// Assigning a variable to itself reads it.
int self_assignment() safe {
  int x = 1;
  std2::optional<const int^> o = .some(^const x); // expected-note {{shared borrow of 'x' created here}}
  mut x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  o = cpy o; // expected-note {{borrow later used here}}
  return match (o) -> int { .some(r) => *r; .none => 0; };
}
