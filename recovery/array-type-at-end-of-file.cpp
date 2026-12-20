// An array type '[T; N]' cut off by the end of the file: the annotation that
// replaces its tokens ends at the last token read, not at a missing ']'.
// REQUIRES: safecxx
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: error: expected ']'
// CHECK: {{[0-9]+ errors? generated}}
#feature on safety
void f() {
  g([int;
