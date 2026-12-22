// A safe function that returns a value must return one on every path, and a
// safe function declared noreturn must not return: the caller is compiled
// on the strength of both. These are errors whatever the warning flags say.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -w -Xclang -verify %s

#feature on safety

[[noreturn]] void die() safe;
enum class E { A, B };

int off_end(bool b) safe {
  if (b) return 1;
} // expected-error {{safe function 'off_end' can reach its end without returning a value}}

int never_returns_a_value() safe {
} // expected-error {{safe function 'never_returns_a_value' can reach its end without returning a value}}

const int^ borrow_off_end(const int^ p, bool b) safe {
  if (b) return p;
} // expected-error {{safe function 'borrow_off_end' can reach its end}}

// static_cast<E>(7) is an E, so the cases don't cover every value.
int enumerators(E e) safe {
  switch (e) { // expected-note {{this switch has a case for every enumerator, but an enumeration can hold other values; add a 'default'}}
  case E::A: return 1;
  case E::B: return 2;
  }
} // expected-error {{safe function 'enumerators' can reach its end}}

int with_default(E e) safe {
  switch (e) {
  case E::A: return 1;
  case E::B: return 2;
  default: die();
  }
}

int enumerators_uninitialized(E e) safe {
  int x; // expected-note {{'x' declared here}}
  switch (e) {
  case E::A: x = 1; break;
  case E::B: x = 2; break;
  }
  return x; // expected-error {{cannot use}}
}

template<class T>
T in_template(T t, bool b) safe {
  if (b) return t;
} // expected-error {{safe function 'in_template<int>' can reach its end}}
int instantiate() safe { return in_template(1, true); } // expected-note {{in instantiation of}}

void lambda() safe {
  auto f = [](bool b) safe -> int {
    if (b) return 1;
  }; // expected-error {{safe lambda can reach its end without returning a value}}
}

int handler() safe {
  unsafe {
    try { return 1; } catch (...) { }
  }
} // expected-error {{safe function 'handler' can reach its end}}

struct Local { ~Local() safe; };

// These return or don't finish on every path.
int dies(bool b) safe { if (b) return 1; die(); }
int loops() safe { while (true) { } }
int throws() safe { unsafe { throw 1; } }
int with_locals(bool b) safe {
  Local l;
  if (b) { Local m; return 1; }
  return 2;
}
void no_value(bool b) safe { if (b) return; }
Local constructed(bool b) safe { Local l; return b ? Local() : Local(); }
int block(bool b) safe { unsafe { return b ? 1 : 2; } }

// Not a safe function: Clang's -Wreturn-type is all there is.
int legacy(bool b) { if (b) return 1; }

[[noreturn]] void returns() safe {
} // expected-error {{safe function 'returns' is declared 'noreturn' but can return}}

[[noreturn]] void returns_sometimes(bool b) safe {
  if (b) die();
  return;
} // expected-error {{safe function 'returns_sometimes' is declared 'noreturn' but can return}}

[[noreturn]] void dies_always() safe { die(); }
[[noreturn]] void spins() safe { for (;;) { } }
[[noreturn]] void legacy_returns() { }

struct Base {
  [[noreturn]] virtual void fail() safe; // expected-note {{overridden virtual function is here}}
  [[noreturn]] virtual void quit() safe;
  [[noreturn]] virtual ~Base() safe;
};
struct Derived : Base {
  void fail() safe override; // expected-error {{'fail' overrides a safe function declared 'noreturn', so it must be declared 'noreturn' too}}
  [[noreturn]] void quit() safe override;
  ~Derived() safe override;
};

interface Quits {
  [[noreturn]] void quit(self^) safe; // expected-note {{'Quits::quit' declared here}}
};
struct Q1 { };
struct Q2 { };
impl Q1 : Quits {
  void quit(self^) safe override { } // expected-error {{implements 'Quits::quit', which is declared 'noreturn', so it must be declared 'noreturn' too}}
};
impl Q2 : Quits {
  [[noreturn]] void quit(self^) safe override { die(); }
};

void late() safe { } // expected-note {{previous definition is here}}
void late() safe __attribute__((noreturn)); // expected-error {{safe function 'late' must be declared 'noreturn' before it is defined}}

// Throwing leaves a constructor without finishing it.
struct Throws {
  int x;
  Throws(bool ok) { if (!ok) throw 1; x = 1; }
};
struct Catches {
  int x; // expected-note {{member 'x' declared here}}
  Catches(bool ok) {
    try { if (!ok) throw 1; x = 1; } catch (int) { }
  } // expected-error {{constructor may not initialize member 'x'}}
};
