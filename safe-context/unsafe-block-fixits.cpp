// An unsafe operation in a safe function gets a note with fix-its that put
// it in an unsafe region, once however many operations the region has:
// - an unsafe-block around an expression, declaration or return statement,
//   in a block or as the body of an 'if' or a loop without braces. The block
//   opens no scope, so a wrapped declaration stays visible. A statement that
//   is the whole of a macro call is wrapped too;
// - 'unsafe' before the condition of an 'if', 'while', 'switch' or 'for';
// - 'unsafe' before a mem-initializer.
// Inputs/unsafe-block-fixits-applied.cpp has the fix-its applied.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s --implicit-check-not=fix-it:
// RUN: %safecxx -std=c++20 -fsyntax-only %S/Inputs/unsafe-block-fixits-applied.cpp

#feature on safety

int legacy(int x); // expected-note 3 {{'legacy' is declared here without 'safe'}}

int deref(int* p) safe {
  int x = *p + *p; // expected-error 2 {{dereferencing a pointer is unsafe in a safe context}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  x = x + *p;      // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  if (*p)          // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                   // expected-note {{put 'unsafe' before the condition}}
    x = legacy(x); // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  return legacy(x); // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}} \
                    // expected-note {{wrap the statement in an 'unsafe' block}}
}
// CHECK: fix-it:"{{.*}}":{20:3-20:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{20:19-20:19}:" }"
// CHECK: fix-it:"{{.*}}":{22:3-22:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{22:14-22:14}:" }"
// CHECK: fix-it:"{{.*}}":{24:7-24:7}:"unsafe "
// CHECK: fix-it:"{{.*}}":{26:5-26:5}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{26:19-26:19}:" }"
// CHECK: fix-it:"{{.*}}":{28:3-28:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{28:20-28:20}:" }"

// The conditions 'unsafe' can be written before, and the bodies of loops
// without braces. A condition gets one note for its two operations.
int loops(int* p, int n) safe {
  int sum = 0;
  while (*p > *p) // expected-error 2 {{dereferencing a pointer is unsafe in a safe context}} \
                  // expected-note {{put 'unsafe' before the condition}}
    ++sum;
  for (int i = 0; i < *p; ++i) // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                               // expected-note {{put 'unsafe' before the condition}}
    sum += p[i]; // expected-error {{pointer arithmetic is unsafe in a safe context}} \
                 // expected-note {{wrap the statement in an 'unsafe' block}}
  switch (*p) { // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                // expected-note {{put 'unsafe' before the condition}}
  case 0:
    sum = *p; // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
              // expected-note {{wrap the statement in an 'unsafe' block}}
    break;
  default:
    break;
  }
  if (n)
    sum = 0;
  else
    sum = *p; // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
              // expected-note {{wrap the statement in an 'unsafe' block}}
  return sum;
}
// CHECK: fix-it:"{{.*}}":{45:10-45:10}:"unsafe "
// CHECK: fix-it:"{{.*}}":{48:19-48:19}:"unsafe "
// CHECK: fix-it:"{{.*}}":{50:5-50:5}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{50:17-50:17}:" }"
// CHECK: fix-it:"{{.*}}":{52:11-52:11}:"unsafe "
// CHECK: fix-it:"{{.*}}":{55:5-55:5}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{55:14-55:14}:" }"
// CHECK: fix-it:"{{.*}}":{64:5-64:5}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{64:14-64:14}:" }"

// A mem-initializer, of a member or of a base, takes 'unsafe' before it.
struct Base {
  int b;
  Base(int v) safe : b(v) {}
};
struct Holder : Base {
  int first;
  int second;
  Holder(const int* p) safe
      : Base(*p),     // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                      // expected-note {{put 'unsafe' before the mem-initializer}}
        first(*p + *p), // expected-error 2 {{dereferencing a pointer is unsafe in a safe context}} \
                        // expected-note {{put 'unsafe' before the mem-initializer}}
        second(0) {}
};
// CHECK: fix-it:"{{.*}}":{87:9-87:9}:"unsafe "
// CHECK: fix-it:"{{.*}}":{89:9-89:9}:"unsafe "

// A statement that is the whole of a macro call is wrapped where the call is
// written. One that is part of a macro's expansion has no fix-it.
#define CHECK_NONZERO(e) ((e) ? (void)0 : (void)legacy(0))
#define READ_INTO(x, p) x = *p; (void)x
void macros(int* p) safe {
  CHECK_NONZERO(*p); // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                     // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}} \
                     // expected-note {{wrap the statement in an 'unsafe' block}}
  int x = 0;
  READ_INTO(x, p); // expected-error {{dereferencing a pointer is unsafe in a safe context}}
}
// CHECK: fix-it:"{{.*}}":{101:3-101:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{101:21-101:21}:" }"

// No fix-it: the first and third clause of a 'for', a condition after an
// init-statement or one that declares a variable, and the condition of a
// 'do', which take no 'unsafe'.
int none(int* p) safe {
  int sum = 0;
  for (sum = *p; sum < 3; sum += *p) {} // expected-error 2 {{dereferencing a pointer is unsafe in a safe context}}
  if (int v = 0; *p > v) {}  // expected-error {{dereferencing a pointer is unsafe in a safe context}}
  if (int v = *p) {}         // expected-error {{dereferencing a pointer is unsafe in a safe context}}
  do { ++sum; } while (*p > sum); // expected-error {{dereferencing a pointer is unsafe in a safe context}}
  return sum;
}

// No fix-it where an error has left the compiler with a part of what is
// written: the cast to an unknown type is dropped, so the condition it knows
// begins at '*p', where 'unsafe' can't go.
int broken(int* p) safe {
  if (static_cast<undeclared_t>(*p) == 1) // expected-error {{unknown type name 'undeclared_t'}} \
                                          // expected-error {{dereferencing a pointer is unsafe in a safe context}}
    return 1;
  return 0;
}

// 'mut', 'cpy' and 'rel' before an expression are not part of it for the
// compiler, and 'unsafe' goes before them.
struct Counter {
  int n = 0;
  void bump(); // expected-note 2 {{'bump' is declared here without 'safe'}}
  bool positive(); // expected-note {{'positive' is declared here without 'safe'}}
};
void keywords(Counter c) safe {
  mut c.bump(); // expected-error {{calling 'bump', which is not 'safe', is unsafe in a safe context}} \
                // expected-note {{wrap the statement in an 'unsafe' block}}
  if (mut c.positive()) // expected-error {{calling 'positive', which is not 'safe', is unsafe in a safe context}} \
                        // expected-note {{put 'unsafe' before the condition}}
    mut c.bump(); // expected-error {{calling 'bump', which is not 'safe', is unsafe in a safe context}} \
                  // expected-note {{wrap the statement in an 'unsafe' block}}
}
// CHECK: fix-it:"{{.*}}":{140:3-140:3}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{140:16-140:16}:" }"
// CHECK: fix-it:"{{.*}}":{142:7-142:7}:"unsafe "
// CHECK: fix-it:"{{.*}}":{144:5-144:5}:"unsafe { "
// CHECK: fix-it:"{{.*}}":{144:18-144:18}:" }"
