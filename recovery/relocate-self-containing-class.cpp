// A class that contains itself is invalid; relocating one does not look
// through its fields, which would never end.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: error: field has incomplete type 'Self'
// CHECK: {{[0-9]+ errors? generated}}
#feature on safety

struct Self {
  Self inner;
};

void f() {
  Self s;
  Self t = rel s;
}
