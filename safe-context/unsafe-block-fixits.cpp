// An unsafe operation in a safe function gets a note with fix-its wrapping
// its statement in an unsafe-block. The block opens no scope, so a wrapped
// declaration stays visible. Only an expression, declaration or return
// statement directly in a block is wrapped, once however many operations it
// has. Inputs/unsafe-block-fixits-applied.cpp has the fix-its applied.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s --implicit-check-not=fix-it:
// RUN: %safecxx -std=c++20 -fsyntax-only %S/Inputs/unsafe-block-fixits-applied.cpp

#feature on safety

int legacy(int x);

int deref(int* p) safe {
  int x = *p + *p; // expected-error 2 {{dereferencing a pointer is unsafe in a safe context}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  x = x + *p;      // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  if (*p)          // expected-error {{dereferencing a pointer is unsafe in a safe context}}
    x = legacy(x); // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}}
  return legacy(x); // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}} \
                    // expected-note {{wrap the statement in an 'unsafe' block}}
}

// CHECK: fix-it:"{{.*}}":{16:3-16:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{16:19-16:19}:" }"
// CHECK: fix-it:"{{.*}}":{18:3-18:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{18:14-18:14}:" }"
// CHECK: fix-it:"{{.*}}":{22:3-22:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{22:20-22:20}:" }"

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@13 2 {{'legacy' is declared here without 'safe'}}
