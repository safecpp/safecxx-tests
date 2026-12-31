// unsafe appears as a block and also before a mem-initializer and before a
// condition expression.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

bool legacy();

struct Foo {
  Foo() safe : unsafe b(legacy()) { }
  bool b;
};

struct Bar {
  Bar() safe : b(legacy()) { }   // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{put 'unsafe' before the mem-initializer}}
  bool b;
};

void conditions() safe {
  if (unsafe legacy()) { }
  if (legacy()) { }              // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{put 'unsafe' before the condition}}
  while (unsafe legacy()) { }
}

int as_statement(int* p) safe {
  if (p) unsafe { return *p; }
  return 0;
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@8 2 {{'legacy' is declared here without 'safe'}}
