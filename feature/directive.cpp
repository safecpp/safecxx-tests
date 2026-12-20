// The #feature directive: known and unknown names, on and off.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on bogus_feature // expected-error-re {{{{.*}}unknown feature{{.*}}}}

#feature on safety
void safe_fn() safe { }

#feature off safety
// With safety off, "safe" is an ordinary identifier again.
int safe = 0;
