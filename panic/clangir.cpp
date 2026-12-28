// ClangIR generates none of the runtime checks, so it refuses safe functions.
//
// REQUIRES: safecxx, clangir
// RUN: not %safecxx -std=c++20 -fclangir -c %s -o /dev/null 2>&1 | FileCheck %s

#feature on safety

// CHECK: error: ClangIR code gen Not Yet Implemented: Safe C++: safe function
int divide(int a, int b) safe { return a / b; }
