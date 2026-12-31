// A constructor that assigns some of a member's fields and not the others
// leaves the member partly initialized.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct P { int x; int y; };
struct B {
  P p; // expected-note {{member 'p' declared here; give it a default member initializer or initialize it in the constructor}}
  B() safe { p.x = 1; } // expected-error {{constructor does not fully initialize member 'p'}}
};
