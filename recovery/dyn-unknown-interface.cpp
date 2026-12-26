// 'dyn' followed by a name that isn't an interface, where the parser looks
// ahead for a template argument list: the error is reported, and parsing goes
// on after the tokens that belong to the type.
//
// REQUIRES: safecxx-safe
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

namespace n {
interface I { int f(const self^) safe; };
}

void unknown_scope() {
  bx<dyn nowhere::display> v; // expected-error {{use of undeclared identifier 'nowhere'}} expected-error {{type-id cannot have a name}}
}

void unknown_name() {
  bx<dyn n::nope> v; // expected-error {{use of undeclared identifier 'nope'}}
  bx<dyn nope> w; // expected-error {{use of undeclared identifier 'nope'}}
}

void unknown_marker() {
  bx<dyn n::I + nowhere::send> v; // expected-error {{use of undeclared identifier 'nowhere'}} expected-error {{type-id cannot have a name}}
}

int after() { return missing; } // expected-error {{use of undeclared identifier 'missing'}}
