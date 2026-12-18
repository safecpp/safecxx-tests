// A local variable read or borrowed before it is initialized gets a fix-it
// that initializes it in its declaration. Each variable's first error
// carries it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

void out(int^ n) safe { *n = 1; }

int uninit(bool b) safe {
  int n; // expected-note {{'n' declared here; initialize it in its declaration}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:8-[[@LINE-1]]:8}:" = 0"
  char buf[4]; // expected-note {{'buf' declared here; initialize it in its declaration}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:14-[[@LINE-1]]:14}:" = {}"
  int maybe; // expected-note {{'maybe' declared here; initialize it in its declaration}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:12-[[@LINE-1]]:12}:" = 0"
  if (b) maybe = 1;
  out(^n); // expected-error {{cannot use uninitialized object 'n' of type 'int'}}
  int m = n;
  return m + buf[0] + maybe; // expected-error {{cannot use uninitialized object 'buf[0]' of type 'char'}} \
                             // expected-error {{cannot use potentially uninitialized object 'maybe' of type 'int'}}
}
