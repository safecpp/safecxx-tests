// Translated from rust-lang/rust library/coretests/tests/cmp.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// test_bool_clamp_panics: clamp with its bounds in the wrong order panics.
// Rust's message is "min > max. min = true, max = false"; std2's names the
// mistake without the values. See cmp.pass.cpp for the rest of the file.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t 2>&1 | FileCheck %s

// CHECK: clamp with bounds in the wrong order

#feature on safety
#include <std2.h>

bool test_bool_clamp_panics() safe {
  return std2::clamp(false, true, false);
}

int main() safe {
  return test_bool_clamp_panics() ? 1 : 0;
}
