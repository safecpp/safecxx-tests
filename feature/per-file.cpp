// #feature applies only to the file that contains it: enabling safety in an
// included header does not enable it in the including file.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -I %S/Inputs %s
// expected-no-diagnostics

#include "safe-header.h"

int safe = 0; // Still an identifier here.

int call_it(int* p) {
  return header_safe_fn(*p);
}
