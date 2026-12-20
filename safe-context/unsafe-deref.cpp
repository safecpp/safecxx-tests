// Dereferencing a raw pointer is an unsafe operation: rejected in a safe
// function, accepted inside an unsafe block.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int deref_in_safe(int* p) safe {
  return *p; // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
}

int deref_in_unsafe_block(int* p) safe {
  unsafe { return *p; }
}

int deref_in_normal_function(int* p) {
  return *p;
}
