// The statement of an arm that leaves a match is checked as it is anywhere
// else: the returned value against the function's return type, 'break' and
// 'continue' against the loop they are in. Only those three statements may
// stand in place of an arm's expression; anything else goes in a block arm.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int wrong_type(std2::optional<int> o) safe {
  int v = match (o) -> int {
    .some(x) => x;
    .none => return std2::string("none"); // expected-error {{no viable conversion from returned value of type 'std2::string'}}
    // expected-note@std2/core.h:* 0+ {{}}
  };
  return v;
}

void no_loop(std2::optional<int> o) safe {
  int v = match (o) -> int {
    .some(x) => x;
    .none => break; // expected-error {{'break' statement not in loop or switch statement}}
  };
  int w = match (o) -> int {
    .some(x) => x;
    .none => continue; // expected-error {{'continue' statement not in loop statement}}
  };
}

void value_missing(std2::optional<int> o) safe {
  match (o) {
    .some(x) => return 1; // expected-error {{void function 'value_missing' should not return a value}}
    .none => return;
  };
}

void other_statement(std2::optional<int> o) safe {
  match (o) {
    .some(x) => if (x > 0) return; // expected-error {{expected expression}}
    .none => void();
  };
}
