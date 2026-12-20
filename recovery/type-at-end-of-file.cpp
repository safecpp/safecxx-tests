// A type that ends the file: the check for a '~is_send' or '~is_sync'
// suffix after it has no token to look ahead at. The compile ends with its
// errors.
// REQUIRES: safecxx
// RUN: not %safecxx -fsyntax-only %s 2>&1 | FileCheck %s
// CHECK: error:
// CHECK: {{[0-9]+ errors? generated}}
int f(int a, [int
