// The double-conversion port (apps/double-conversion): its algorithms are
// safe functions over slices, behind the legacy API. This runs its own
// tests.
// REQUIRES: safecxx, app-double-conversion
// RUN: %safecxx -std=c++20 -O1 -I %S/../../apps/double-conversion %S/../../apps/double-conversion/double-conversion/*.cc %S/../../apps/double-conversion/test/cctest/*.cc -lstdc++ -lm -o %t
// RUN: %t | FileCheck %s

// CHECK: Ran 95 tests.
