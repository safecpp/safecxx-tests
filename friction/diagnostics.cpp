// Notes and fix-its for mistakes that MIGRATION_FRICTION.md records.
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety
#include <std2.h>

// '^v' under 'match (x)' is a shared borrow, which the error explains.
void set(int^ p) safe; // expected-note {{no known conversion from 'const int ^' to 'int ^'}}
void weak(std2::optional<int> o) safe {
  match (o) {
    .some(^v) => set(v); // expected-error {{no matching function for call to 'set'}} expected-note {{'^v' is a shared borrow here, because 'match' reads its operand; write 'match (mut ...)' to borrow it mutably}}
    .none => void();
  };
  match (o) {
    .some(^v) => { int^ p = v; void(); } // expected-error {{cannot initialize}} expected-note {{'^v' is a shared borrow here}}
    .none => void();
  };
  match (mut o) { .some(^v) => set(v); .none => void(); };
}
void through_const(const std2::optional<int>^ o) safe {
  match (*o) {
    .some(^v) => { int^ p = v; void(); } // expected-error {{cannot initialize}}
    .none => void();
  };
}

// The elements of an array are initialized together.
void array() safe {
  [int; 2] x; // expected-note {{'x' declared here}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:13-[[@LINE-1]]:13}:"{}"
  x[0] = 1; // expected-error {{cannot use uninitialized object 'x'}}
}

// A type is printed as it was written.
struct S { int x; };
using my_int = int;
void alias(S s) safe { my_int^ p = ^s; } // expected-error {{'my_int ^'}}
