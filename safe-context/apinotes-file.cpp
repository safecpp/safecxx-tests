// -fsafecxx-apinotes=<file> loads API notes that apply to declarations in
// every file. A library can use it to mark its functions safe without
// changing its headers.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -I %S/Inputs -fsafecxx-apinotes=%S/Inputs/mylib.apinotes -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -I %S/Inputs -fsafecxx-apinotes=%S/Inputs/missing.apinotes %s 2>&1 | FileCheck --check-prefix=MISSING %s
// MISSING: error opening '{{.*}}missing.apinotes': file not found

#include "mylib.h"

#feature on safety

int use(mylib::Widget w) safe {
  int r = mylib::checked(1);
  r += w.size();
  r += mylib::legacy(2); // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  return r;
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@mylib.h:7 {{'legacy' is declared here without 'safe'}}
