// Translated from rust-lang/rust library/coretests/tests/option.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// The file's three #[should_panic] tests. The list of what is not
// translated is in option.pass.cpp.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t test_option_too_much_dance 2>&1 | FileCheck %s
// RUN: not --crash %t test_unwrap_panic1 2>&1 | FileCheck %s
// RUN: not --crash %t test_unwrap_panic2 2>&1 | FileCheck %s
// CHECK: is none

#include <cstring>

#feature on safety
#include <std2.h>

struct A { };

void test_option_too_much_dance() safe {
  std2::optional<A> y = .some(A{});
  A _y2 = mut y.take().or_panic();
  A _y3 = mut y.take().or_panic();
}

void test_unwrap_panic1() safe {
  std2::optional<long> x = .none;
  x.or_panic();
}

void test_unwrap_panic2() safe {
  std2::optional<std2::string> x = .none;
  (rel x).or_panic();
}

int main(int argc, char** argv) safe {
  unsafe { const char* name = argc > 1 ? argv[1] : ""; }
  unsafe { if (!std::strcmp(name, "test_option_too_much_dance")) test_option_too_much_dance(); }
  unsafe { if (!std::strcmp(name, "test_unwrap_panic1")) test_unwrap_panic1(); }
  unsafe { if (!std::strcmp(name, "test_unwrap_panic2")) test_unwrap_panic2(); }
  return 0;
}
