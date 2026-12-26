// The arms that a constant condition never chooses take nothing from the
// code after them: glibc's assert names its argument twice, once in an arm
// that never runs.
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S {
  S() safe {}
  S(S^) = delete;
  ~S() safe {}
};

bool take(S s) safe { return true; }

void never_chosen() safe {
  S s;
  int i = 1 ? 1 : bool(take(rel s));
  take(rel s);
}

void as_assert_does() safe {
  S s;
  bool(take(rel s)) ? void(1 ? 1 : bool(take(rel s))) : void(0);
}

void chosen() safe {
  S s;
  int i = 0 ? 1 : bool(take(rel s)); // expected-note {{relocated here}}
  take(rel s); // expected-error {{cannot use 's' of type 'S' after it was relocated}}
}

void not_constant(bool b) safe {
  S s;
  int i = b ? 1 : bool(take(rel s)); // expected-note {{relocated here}}
  take(rel s); // expected-error {{cannot use 's'}}
}
