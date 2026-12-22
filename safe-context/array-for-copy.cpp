// A range-based for over a built-in array stays within the array, so the
// pointer operations it is built from are not unsafe operations. The copy of
// each element into the loop variable is checked like any other copy.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct legacy_copy {
  int v;
  legacy_copy(int v) safe : v(v) {}
  legacy_copy(const legacy_copy &o) : v(o.v) {}
};
struct safe_copy {
  int v;
  safe_copy(int v) safe : v(v) {}
  safe_copy(const safe_copy^ o) safe : v(o->v) {}
};

int ints() safe {
  int arr[3] = {1, 2, 3};
  int n = 0;
  for (int e : arr) n += e;
  return n;
}

int not_safe_copy() safe {
  legacy_copy arr[2] = {legacy_copy(1), legacy_copy(2)};
  int n = 0;
  for (legacy_copy e : arr) n += e.v; // expected-error {{implicit copy from an lvalue of type 'legacy_copy' is not allowed}} expected-error {{calling constructor 'legacy_copy', which is not 'safe', is unsafe in a safe context}}
  return n;
}

int safe_copy_constructor() safe {
  safe_copy arr[2] = {safe_copy(1), safe_copy(2)};
  int n = 0;
  for (safe_copy e : arr) n += e.v; // expected-error {{implicit copy from an lvalue of type 'safe_copy' is not allowed}}
  return n;
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@12 {{'legacy_copy' is declared here without 'safe'}}
