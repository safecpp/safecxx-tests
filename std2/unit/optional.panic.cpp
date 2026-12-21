// std2::optional: unwrap and expect on none panic.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t unwrap 2>&1 | FileCheck %s --check-prefix=UNWRAP
// RUN: not --crash %t expect 2>&1 | FileCheck %s --check-prefix=EXPECT

#include <cstring>

#feature on safety
#include <std2.h>

std2::optional<int> none() safe { return .none; }

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe { bool unwrap = !std::strcmp(mode, "unwrap"); }
  unsafe { bool expect = !std::strcmp(mode, "expect"); }
  int v = 0;
  // UNWRAP: is none
  if (unwrap) v = none().or_panic();
  // EXPECT: a value was required
  if (expect) v = none().expect("a value was required");
  return v;
}
