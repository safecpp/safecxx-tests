// std2::expected: unwrap and expect on an error, and unwrap_err on a value,
// panic.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t unwrap 2>&1 | FileCheck %s --check-prefix=UNWRAP
// RUN: not --crash %t expect 2>&1 | FileCheck %s --check-prefix=EXPECT
// RUN: not --crash %t unwrap_err 2>&1 | FileCheck %s --check-prefix=ERR

#include <cstring>

#feature on safety
#include <std2.h>

std2::expected<int, long> ok() safe { return .ok(1); }
std2::expected<int, long> err() safe { return .err(2L); }

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe { bool unwrap = !std::strcmp(mode, "unwrap"); }
  unsafe { bool expect = !std::strcmp(mode, "expect"); }
  unsafe { bool unwrap_err = !std::strcmp(mode, "unwrap_err"); }
  long v = 0;
  // UNWRAP: is err
  if (unwrap) v = err().or_panic();
  // EXPECT: a value was required
  if (expect) v = err().expect("a value was required");
  // ERR: is ok
  if (unwrap_err) v = ok().err_or_panic();
  return (int)v;
}
