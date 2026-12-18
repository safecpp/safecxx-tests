// Errors in [[unsafe::send]] and [[unsafe::sync]]: a condition that is not
// a constant, too many arguments, and a declaration that is not a class.
// Without safety, '~is_send' is not a type trait.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int nonconstant(); // expected-note {{declared here}}
struct [[unsafe::send(nonconstant())]] Bad1 {}; // expected-error {{not an integral constant expression}} \
                                                 // expected-note {{non-constexpr function 'nonconstant'}}
struct [[unsafe::sync(true, false)]] Bad2 {}; // expected-error {{'unsafe::sync' attribute takes no more than 1 argument}}
[[unsafe::sync]] void not_a_class(); // expected-warning {{only applies to}}

#feature off safety

struct Legacy {}; // expected-note {{declared here}}
bool legacy = Legacy~is_send; // expected-error {{'Legacy' does not refer to a value}}
