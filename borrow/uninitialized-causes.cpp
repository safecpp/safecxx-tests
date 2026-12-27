// A use of an object without a value is reported once for each declaration,
// 'rel' or 'drp' that left it without one.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S { int v; ~S() safe {} };
void take(S) safe;
S make() safe;

void two_causes() safe {
  S s; // expected-note {{'s' declared here}}
  take(rel s); // expected-error {{cannot use uninitialized object 's' of type 'S'}}
  take(rel s);
  s = make();
  take(rel s); // expected-note {{'s' relocated here}}
  take(rel s); // expected-error {{cannot use 's' of type 'S' after it was relocated}}
  take(rel s);
  s = make();
  drp s; // expected-note {{'s' dropped here}}
  drp s; // expected-error {{cannot use 's' of type 'S' after it was dropped}}
}

void one_of_them_is_new(bool b) safe {
  S s = make();
  take(rel s); // expected-note 2 {{'s' relocated here}}
  int a = s.v; // expected-error {{cannot use 's.v' of type 'int' after it was relocated}}
  a = s.v;
  if (b) {
    s = make();
    drp s; // expected-note {{'s' dropped here}}
  }
  a = s.v; // expected-error {{cannot use 's.v' of type 'int' after it was relocated or dropped}}
}
