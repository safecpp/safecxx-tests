// C migration fixture, stage 2: the dangling-pointer bug of the C program
// does not compile. In C, intbuf_max's result is "valid until the next
// intbuf_push", a rule in a comment. Here the result borrows the buffer, so
// pushing while it is in use is an error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#include "Inputs/intbuf-safe.h"

// The feature is per file: the header turned it on for itself only.
#feature on safety

int dangling() safe {
  intbuf b{};
  intbuf_push(^b, 5);
  std2::optional<int^> first = intbuf_max(^b); // expected-note {{mutable borrow of 'b' created here}}
  for (int i = 0; i < 100; ++i)
    intbuf_push(^b, i); // expected-error {{cannot mutably borrow 'b' while it is mutably borrowed}}
  return match(first) -> int { .some(m) => *m; .none => -1; }; // expected-note {{borrow later used here, through 'first'}}
}

// Used and done with before the next push: accepted.
int fine() safe {
  intbuf b{};
  intbuf_push(^b, 5);
  int max = match(intbuf_max(^b)) -> int { .some(m) => *m; .none => -1; };
  intbuf_push(^b, max);
  return max;
}
