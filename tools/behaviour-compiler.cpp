// behaviour-compiler.py ignores the wording of errors but not their lines.
// REQUIRES: safecxx
// RUN: %python %S/behaviour-compiler.py %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %python %S/behaviour-compiler.py %safecxx -std=c++20 -fsyntax-only -DMISSING -Xclang -verify %s 2>&1 | FileCheck --check-prefix=MISSING %s
// RUN: not %python %S/behaviour-compiler.py %safecxx -std=c++20 -fsyntax-only -DEXTRA -Xclang -verify %s 2>&1 | FileCheck --check-prefix=EXTRA %s
// RUN: %python %S/behaviour-compiler.py --list %S | FileCheck --check-prefix=LIST --allow-empty %s
// LIST-NOT: behaviour-compiler.cpp

#feature on safety

void deref(int* p) safe {
  *p = 1; // expected-error {{not the words that the compiler uses}}
  // expected-error@+1 {{nor these}}
  *p = 2;
}

#ifdef MISSING
// MISSING: behaviour-compiler.cpp:[[@LINE+1]]: expected an error
int fine(); // expected-error {{no error is given}}
#endif

#ifdef EXTRA
// EXTRA: behaviour-compiler.cpp:[[@LINE+1]]: unexpected error
int bad = "text";
#endif
