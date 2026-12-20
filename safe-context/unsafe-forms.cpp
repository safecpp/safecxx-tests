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
  Bar() safe : b(legacy()) { }   // expected-error-re {{{{.*}}unsafe{{.*}}}}
  bool b;
};

void conditions() safe {
  if (unsafe legacy()) { }
  if (legacy()) { }              // expected-error-re {{{{.*}}unsafe{{.*}}}}
  while (unsafe legacy()) { }
}

int as_statement(int* p) safe {
  if (p) unsafe { return *p; }
  return 0;
}
