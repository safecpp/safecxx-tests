// Errors in match expressions.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify \
// RUN:   %s

#feature on safety

struct S { // expected-note 2{{candidate constructor}}
  int i;
};

choice C {
  default a,
  b(int),
  c(S),
};

enum class F { f1 };

int n = 1; // expected-note {{declared here}}

void patterns(C c, int i, char ch, F f) {
  (void)match(i) { .a => 0; _ => 1; }; // expected-error {{pattern '.a' cannot match a value of type 'int', which is not a choice type}}
  (void)match(f) { .f1 => 0; }; // expected-error {{pattern '.f1' cannot match a value of type 'F', which is not a choice type}}
  (void)match(c) { .z => 0; }; // expected-error {{'z' is not an alternative of choice 'C'}}
  (void)match(c) { .a(x) => 0; }; // expected-error {{choice alternative 'a' has no payload to match}}
  (void)match(c) { .b() => 0; }; // expected-error {{expected a pattern}}
  (void)match(c) { 1 => 0; }; // expected-error {{a value pattern cannot match a value of type 'C'; it must be an integral or enumeration type}}
  (void)match(ch) { 300 => 0; _ => 1; }; // expected-error {{match pattern value evaluates to 300, which cannot be narrowed to type 'char'}} \
                                 // expected-warning {{implicit conversion from 'int' to 'char' changes value from 300 to 44}}
  (void)match(i) { (n) => 0; }; // expected-error {{match pattern value is not a constant expression}} \
                                // expected-note {{read of non-const variable 'n' is not allowed in a constant expression}}
  (void)match(i) { "s" => 0; }; // expected-error {{value of type 'const char[2]' is not implicitly convertible to 'int'}}
  (void)match(i) { C::a => 0; }; // expected-error {{a pattern that is not a literal must be parenthesized}}
  (void)match(i) { ::n => 0; }; // expected-error {{a pattern that is not a literal must be parenthesized}}
  (void)match(c) { 0..5 => 0; }; // expected-error {{a range pattern cannot match a value of type 'C'; it must be an integer type}}
  (void)match(i) { {int}(x) => 0; }; // expected-error {{a type pattern for 'int' cannot match a value of type 'int', which is not a choice type}}
  (void)match(i) { [x, y] => 0; }; // expected-error {{an aggregate pattern cannot match a value of type 'int'; it must be a tuple, an array of known bound, a slice or an aggregate class}}
}

void bindings(C c, S s) {
  (void)match(c) { .b(x) | .a => 0; _ => 1; }; // expected-error {{each alternative of an or-pattern must bind the same names; 'x' is not bound in every alternative}}
  (void)match(c) { .a | .b(x) => 0; _ => 1; }; // expected-error {{each alternative of an or-pattern must bind the same names; 'x' is not bound in every alternative}}
  (void)match(c) { .b(x) | .c(x) => 0; _ => 1; }; // expected-error {{'x' is bound to type 'S' here but to type 'int' in an earlier alternative of the or-pattern}}
  (void)match(c) { x @ .b(x) => 0; _ => 1; }; // expected-error {{'x' is bound more than once in the same pattern}}
  (void)match(c) { .b(x) => 0; _ => x; }; // expected-error {{use of undeclared identifier 'x'}}
  (void)match(c) { .b(x) if s => 0; _ => 1; }; // expected-error {{value of type 'S' is not contextually convertible to 'bool'}}
}

void operands(int *p) {
  (void)match(p) { _ => 0; }; // expected-error {{cannot match a value of pointer type 'int *'; dereference it first}}
  (void)match(void()) { _ => 0; }; // expected-error {{cannot form a reference to 'void'}}
}

void arms(C c) {
  (void)match(c) { .a => 1; _ => 'c'; }; // expected-error {{match arm has type 'char', but an earlier arm has type 'int'; give the match a result type with '-> type'}} \
                                         // expected-note {{earlier arm of type 'int' is here}}
  (void)match(c) { .a => (void)0; _ => 1; }; // expected-error {{match arm has type 'int', but an earlier arm has type 'void'}} \
                                             // expected-note {{earlier arm of type 'void' is here}}
  (void)match(c) { _ 0; }; // expected-error {{expected '=>' after a match pattern}}
  (void)match(c) { .a => 0 _ => 1; }; // expected-error {{expected ';'}}
  (void)match(c) { .a => { }; _ => { 1; }; }; // expected-error {{match arm has type 'int', but an earlier arm has type 'void'}} \
                                             // expected-note {{earlier arm of type 'void' is here}}
  (void)match(c) -> S { _ => 1; }; // expected-error {{no viable conversion from 'int' to 'S'}}
}
