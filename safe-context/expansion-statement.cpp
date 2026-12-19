// The body of a C++26 expansion statement is held in a declaration that
// neither the unsafe-operation check nor the borrow checker looks into, so
// where the safety feature is on the statement is rejected instead of being
// accepted unchecked. Where the feature is off it works as in standard C++.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++26 -fsyntax-only -Xclang -verify %s

struct P { int a; int b; };

int legacy() {
  P p{1, 2};
  int total = 0;
  template for (auto x : p) total += x;
  return total;
}

#feature on safety

int unsafe_operation(int *p) safe {
  (int, int) t = (4, 5);
  int total = 0;
  template for (auto x : t) total += *p; // expected-error {{expansion statements are not supported yet where the safety feature is on: their bodies are not checked}}
  return total;
}

int borrow_conflict() safe {
  (int, int) t = (4, 5);
  int total = 0;
  const int^ r = ^const total;
  template for (auto x : t) total += x; // expected-error {{expansion statements are not supported yet where the safety feature is on}}
  return *r;
}

// Not only in safe functions: every function of a file with the feature on
// is borrow-checked.
int not_safe() {
  P p{1, 2};
  int total = 0;
  template for (auto x : p) total += x; // expected-error {{expansion statements are not supported yet where the safety feature is on}}
  return total;
}
