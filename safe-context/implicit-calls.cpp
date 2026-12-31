// Implicit calls and implicit pointer operations in a safe context: object
// construction and destruction, constructor initializers, member and base
// destruction, default arguments, range-based for loops, discarded
// statements, condition variables and lambdas.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Legacy {
  Legacy();
  ~Legacy();
};

struct Checked {
  Checked() safe;
  ~Checked() safe;
};

struct Trivial {
  int i;
};

void locals() safe {
  Checked c;
  Trivial t;
  Legacy l; // expected-error {{calling constructor 'Legacy', which is not 'safe', is unsafe in a safe context}} \
            // expected-error {{calling destructor '~Legacy', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { Legacy in_block; }
}

Legacy make_legacy() safe;

void temporaries() safe {
  make_legacy(); // expected-error {{calling destructor '~Legacy', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { make_legacy(); }
}

struct HasLegacyMember {
  // The implicit construction of 'm' and the implicit destruction of 'm'
  // both call functions that are not safe.
  HasLegacyMember() safe {} // expected-error {{calling constructor 'Legacy', which is not 'safe', is unsafe in a safe context}}
  ~HasLegacyMember() safe {} // expected-error {{calling destructor '~Legacy', which is not 'safe', is unsafe in a safe context}}
  Legacy m;
};

struct HasCheckedMember {
  HasCheckedMember() safe {}
  ~HasCheckedMember() safe {}
  Checked m;
};

int legacy_value();
int checked_value() safe;

struct DefaultInit {
  DefaultInit() safe {} // expected-error-re {{calling 'legacy_value'{{.*}}}}
  int a = legacy_value();
  int b = checked_value();
};

void takes_default(int x = legacy_value()) safe;

void default_args() safe {
  takes_default(); // expected-error-re {{calling 'legacy_value'{{.*}}}}
  takes_default(1);
}

int sum_array() safe {
  int arr[3] = {1, 2, 3};
  int total = 0;
  for (int x : arr)
    total += x;
  return total;
}

struct LegacyRange {
  int *begin();
  int *end();
};

void range_over_legacy(LegacyRange r) safe {
  // Calling begin() and end(), and incrementing and dereferencing the
  // pointer they return.
  for (int x : r) // expected-error 4 {{unsafe in a safe context}}
    (void)x;
}

template <bool B> int discarded(int *p) safe {
  if constexpr (B)
    return *p; // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  else
    return 0;
}
int use_discarded(int *p) safe {
  return discarded<false>(p) +
         discarded<true>(p); // expected-note {{in instantiation of function template specialization}}
}

void condition_variable(int *p) safe {
  if (int v = *p) // expected-error {{dereferencing a pointer is unsafe in a safe context}}
    (void)v;
  if (unsafe int v = *p)
    (void)v;
}

void lambdas() safe {
  // The body of a lambda is a separate function, checked only when its call
  // operator is safe.
  auto f = [](int *p) { return *p; };
  (void)f;
}

int read_through_pointer(Trivial *t) safe {
  return t->i; // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void indirect(void (*fp)(), void (*sfp)() safe) safe {
  fp(); // expected-error {{calling a function that is not 'safe' is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  sfp();
}

void deletes(Trivial *t) safe {
  delete t; // expected-error {{a delete-expression is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@11 2 {{'Legacy' is declared here without 'safe'}}
// expected-note@12 3 {{'~Legacy' is declared here without 'safe'}}
// expected-note@53 2 {{'legacy_value' is declared here without 'safe'}}
// expected-note@78 {{'begin' is declared here without 'safe'}}
// expected-note@79 {{'end' is declared here without 'safe'}}
