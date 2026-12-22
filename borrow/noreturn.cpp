// A path that ends in a call to a noreturn function doesn't reach the end
// of the function, so a constructor need not have initialized its members
// there; every other path still must. A function marked analyzer_noreturn
// can return, so what follows a call to it is checked.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

[[noreturn]] void die() safe;
void report() safe __attribute__((analyzer_noreturn));

struct Fatal { [[noreturn]] ~Fatal() safe; };
struct Named { Named() safe; ~Named() safe; };

struct Asserts {
  int x;
  Asserts(bool ok) safe { ok ? void(0) : die(); x = 1; }
};
struct AssertsLegacy {
  int x;
  AssertsLegacy(bool ok) { ok ? void(0) : die(); x = 1; }
};
struct Branch {
  int x;
  Branch(bool ok) safe { if (!ok) die(); x = 1; }
};
struct WithLocal {
  int x;
  WithLocal(bool ok) safe { Named n; if (!ok) die(); x = 1; }
};
struct Loop {
  int x;
  Loop(int n) safe { while (n > 0) { if (n == 7) die(); --n; } x = n; }
};
struct Never {
  int x;
  Never() safe { die(); }
};
struct FatalLocal {
  int x;
  FatalLocal(bool ok) safe { if (!ok) { Fatal f; } x = 1; }
};

struct OtherPath {
  int x; // expected-note {{member 'x' declared here}}
  OtherPath(bool ok, bool set) safe {
    if (!ok) die();
    if (set) x = 1;
  } // expected-error {{constructor may not initialize member 'x'}}
};
struct UseBeforeDie {
  int x; // expected-note {{'x' declared here}}
  UseBeforeDie() safe {
    int v = x; // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
    die();
  }
};
struct Reports {
  int x; // expected-note {{member 'x' declared here}}
  Reports(bool ok) safe {
    if (ok) x = 1; else report();
  } // expected-error {{constructor may not initialize member 'x'}}
};

int one_path(bool ok) safe {
  int x;
  if (ok) x = 1; else die();
  return x;
}

int after_report() safe {
  int x; // expected-note {{'x' declared here}}
  report();
  return x; // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
}

int borrow_after_report() safe {
  const int^ p;
  {
    int y = 1;
    p = ^const y; // expected-note {{shared borrow of 'y' created here}}
    report();
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *p; // expected-note {{borrow later used here}}
}

// Borrows made before a noreturn call are still checked up to it.
void borrow_before_die() safe {
  int y = 1;
  int^ a = ^mut y; // expected-note {{mutable borrow of 'y' created here}}
  int v = y; // expected-error {{cannot read 'y' while it is mutably borrowed}}
  *a = v; // expected-note {{borrow later used here}}
  die();
}
