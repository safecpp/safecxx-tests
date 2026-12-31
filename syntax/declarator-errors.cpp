// Mistakes in a function declarator: 'safe' before the exception
// specification, a lifetime-parameter-list with a name missing or with no
// parameter list after it, a borrow whose '/' has no lifetime after it, and
// two declarations of one function that disagree on 'safe'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

void before_noexcept() safe noexcept; // expected-error {{'safe' must follow the exception specification}}

void missing_name/(a, )(int^/a x); // expected-error {{expected a lifetime parameter name}}
void missing_constraint/(a where 3 : a)(int^/a x); // expected-error {{expected a lifetime parameter name}}

int no_parameters/(a); // expected-error {{a lifetime-parameter-list must be followed by a function parameter list}}

// A '/' after the '^' of a declarator can only begin a lifetime argument.
void no_lifetime(int^/); // expected-error {{expected a lifetime name after '/'}}
void number_for_lifetime(int^/ 3 x); // expected-error {{expected a lifetime name after '/'}} \
                                     // expected-error {{expected ')'}} expected-note {{to match this '('}}
// In an expression '^' and '/' are operators as ever.
int operators(int a, int b) { return a ^ b / 2; }

// The safe-specifier is part of the function's type, so every declaration
// has it or none does.
void first_safe() safe; // expected-note {{previous declaration is here}}
void first_safe(); // expected-error {{'first_safe' is declared with 'safe' in a previous declaration}}
void later_safe(); // expected-note {{previous declaration is here}}
void later_safe() safe; // expected-error {{'later_safe' is declared without 'safe' in a previous declaration}}
