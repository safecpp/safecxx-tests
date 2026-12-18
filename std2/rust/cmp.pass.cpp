// Translated from rust-lang/rust library/coretests/tests/cmp.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 2 of the file's 19 tests are translated here, test_max_min_signedness and
// test_ord_max_min, and 1, test_bool_clamp_panics, in cmp.panic.cpp. Not
// translated:
//   - the Ordering type and its methods (9): cmp on integers, booleans and
//     borrows, reverse, then, then_with, and their use in constants and
//     patterns. std2 orders by `<` and has no three-way result type.
//   - std2 has no such function (5): min_by, max_by, minmax_by, min_by_key
//     and max_by_key.
//   - test_user_defined_eq and cmp_default (2): they test the comparison
//     operators Rust derives from eq and partial_cmp, a language feature.
//   - the const_cmp and const_splat modules: compile-time assertions about
//     const trait implementations and about smallest and largest, which
//     std2 doesn't have.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"
#include <cstdint>

#feature on safety

void test_max_min_signedness() safe {
  using u8 = std::uint8_t;
  using i8 = std::int8_t;
  // Check the "same" 8-bit values where the signedness of the operation
  // matters.
  CHECK_EQ(std2::max<u8>(0, 255), 255);
  CHECK_EQ(std2::max<u8>(255, 0), 255);
  CHECK_EQ(std2::min<u8>(0, 255), 0);
  CHECK_EQ(std2::min<u8>(255, 0), 0);
  CHECK_EQ(std2::max<i8>(0, -1), 0);
  CHECK_EQ(std2::max<i8>(-1, 0), 0);
  CHECK_EQ(std2::min<i8>(0, -1), -1);
  CHECK_EQ(std2::min<i8>(-1, 0), -1);
}

void test_ord_max_min() safe {
  CHECK_EQ(std2::max(1, 2), 2);
  CHECK_EQ(std2::max(2, 1), 2);
  CHECK_EQ(std2::min(1, 2), 1);
  CHECK_EQ(std2::min(2, 1), 1);
  CHECK_EQ(std2::max(1, 1), 1);
  CHECK_EQ(std2::min(1, 1), 1);
}

int main() safe {
  test_max_min_signedness();
  test_ord_max_min();
  return 0;
}
