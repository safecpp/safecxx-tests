// A class nested in an interface is an error. The class is complete by then
// and stays valid.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: error: an interface can only declare associated types and member functions
// CHECK: {{[0-9]+ errors? generated}}
#feature on safety
interface I {
  struct plain { };
};
