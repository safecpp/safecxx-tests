// 'unsafe' before the body of a match arm allows unsafe operations in that
// body only: not in the operand, a guard or another arm. It comes before each
// form of body: an expression, a block, and a return, break or continue.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DVALID -Werror -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT
// RUN: %safecxx -std=c++20 -fsyntax-only -DVALID -Xclang -ast-dump -Xclang -ast-dump-filter=forms %s | FileCheck %s --check-prefix=DUMP

#feature on safety

int legacy(int x); // expected-note 0+ {{'legacy' is declared here without 'safe'}}
int checked(int x) safe;

choice C {
  a(int),
  b,
  c,
};

int forms(C v, int* p) safe {
  while (true) {
    int x = match (v) -> int {
      .a(n) if n > 1 => unsafe legacy(n);
      .a(n) => unsafe { int y = *p; y + n; }
      .b => unsafe return legacy(3);
      .c => 4;
    };
    if (x) return x;
  }
}

// DUMP: SafeCxxMatchExpr {{.*}} arms 4 unsafe_arm 0 unsafe_arm 1 unsafe_arm 2 'int'
// PRINT: .a(n) if n > 1 => unsafe legacy(n);

// The result may be converted by an unsafe function, a borrow of a parameter
// may be returned, and a template keeps the 'unsafe' of its arms.
struct Legacy { Legacy(int); };
Legacy converted(int x) safe {
  return match (x) -> Legacy {
    0 => unsafe 1;
    _ => unsafe 2;
  };
}
template <class T> T load(const T* p, bool b) safe {
  return match (b) {
    true => unsafe *p;
    false => T();
  };
}
int loaded(const int* p) safe { return load(p, true); }

// A nested match is part of the region.
int nested(int x) safe {
  return match (x) {
    0 => unsafe match (x) { 1 => legacy(1); _ => 2; };
    _ => 3;
  };
}

// Just before the ';', 'unsafe' is a name.
int name(int x) {
  int unsafe = x;
  return match (x) { 0 => unsafe; _ => 1; };
}

static_assert(!safe(match (1) { _ => legacy(1); }));
static_assert(safe(match (1) { _ => unsafe legacy(1); }));

#ifndef VALID

int operand(int* p) safe {
  return match (*p) {          // expected-error {{dereferencing a pointer is unsafe}} expected-note {{wrap the statement in an 'unsafe' block}}
    0 => unsafe legacy(1);
    _ => 2;
  };
}

int guard(int x, int* p) safe {
  return match (x) {
    0 if *p == 1 => unsafe *p; // expected-error {{dereferencing a pointer is unsafe}} expected-note {{wrap the statement in an 'unsafe' block}}
    _ => 2;
  };
}

// The fix-it puts 'unsafe' before the arm's expression, once.
int other(int x, int* p) safe {
  return match (x) {
    0 => unsafe *p;
    1 => *p + *p;              // expected-error 2 {{dereferencing a pointer is unsafe}} expected-note {{put 'unsafe' before the match arm's expression}}
    2 => { *p; }               // expected-error {{dereferencing a pointer is unsafe}} expected-note {{wrap the statement in an 'unsafe' block}}
    _ => return legacy(x);     // expected-error {{calling 'legacy', which is not 'safe', is unsafe}} expected-note {{wrap the statement in an 'unsafe' block}}
  };
}
// CHECK: fix-it:"{{.*}}":{90:10-90:10}:"unsafe "

// 'unsafe' doesn't turn off the borrow checker.
void use(const int^ r) safe;
void borrowed(int x) safe {
  int i = 1;
  const int^ r = ^const i;     // expected-note {{shared borrow of 'i' created here}}
  match (x) {
    0 => unsafe { i = legacy(2); void(); } // expected-error {{cannot write to 'i' while it is borrowed}}
    _ => void();
  };
  use(r);                      // expected-note {{borrow later used here}}
}

// 'unsafe' has to be followed by a body.
int malformed(int x) safe {
  return match (x) {
    unsafe 0 => 1;             // expected-error {{expected '=>' after a match pattern}}
    _ => 2;
  };
}

#endif
