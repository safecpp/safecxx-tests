// Translated from rust-lang/rust library/coretests/tests/result.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The one #[should_panic] test that std2 can express. The list of what is
// not translated is in result.pass.cpp.
//
// test_expect_err: the original expects the panic message
// `Got expected error: "All good"`. std2's expect prints the message it is
// given and not the error, so only the first part is checked.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t 2>&1 | FileCheck %s
// CHECK: Got expected error

#feature on safety
#include <std2.h>

void test_expect_err() safe {
  std2::expected<long, std2::string_view> err = .err("All good");
  err.expect("Got expected error");
}

int main() safe {
  test_expect_err();
  return 0;
}
