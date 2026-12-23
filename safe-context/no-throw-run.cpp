// An exception that reaches a safe function from the code it calls ends the
// program: it never unwinds through the safe frame to a handler beyond it.
// Exceptions between functions that are not safe work as usual.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t legacy | FileCheck %s --check-prefix=LEGACY
// RUN: not --crash %t through-safe 2>&1 | FileCheck %s --check-prefix=SAFE
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt
// RUN: not --crash %t.opt through-safe 2>&1 | FileCheck %s --check-prefix=SAFE

#include <cstdio>
#include <cstring>

#feature on safety

void thrower(int n) {
  if (n > 0) throw n;
}

// Calls throwing code from an unsafe block; the exception may not leave.
void safe_middle(int n) safe {
  unsafe { thrower(n); }
}

void plain_middle(int n) {
  thrower(n);
}

int main(int argc, char** argv) {
  if (argc > 1 && !strcmp(argv[1], "legacy")) {
    try {
      plain_middle(7);
    } catch (int n) {
      // LEGACY: caught 7
      printf("caught %d\n", n);
    }
    return 0;
  }
  try {
    safe_middle(7);
  } catch (int n) {
    // SAFE-NOT: caught
    printf("caught %d\n", n);
    fflush(stdout);
    return 0;
  }
  // SAFE-NOT: returned
  puts("returned");
  return 0;
}
// libstdc++ says "terminate called", libc++ "terminating".
// SAFE: terminat
