// The level-1 file builds cleanly with the fork, which finds
// safecxx_compat.h in its resource directory and checks the safe functions.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Wall -Wextra -Werror %S/Inputs/level1.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

// With the fork, the macros expand to the Safe C++ keywords, so the checks
// apply.
#include <safecxx_compat.h>
#feature on safety

int deref(const int *p) SAFECXX_SAFE {
  return *p; // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

static_assert(safe(deref(nullptr)));
