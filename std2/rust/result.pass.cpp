// Translated from rust-lang/rust library/coretests/tests/result.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 5 of the file's 30 tests are translated: 4 here and 1 that panics in
// result.panic.cpp. Not translated:
//   - rejected by std2 (see the comment below): test_and_then
//   - std2::expected has no such function: test_and, test_or, test_or_else,
//     test_collect, test_fmt_default, test_unwrap_or_else,
//     test_unwrap_or_else_panic, test_unwrap_unchecked,
//     test_unwrap_err_unchecked, test_expect_err_err, test_expect_err_ok
//     (std2 has unwrap_err but no expect_err), test_iter, test_iter_mut,
//     test_unwrap_or_default, test_into_ok, test_into_err, test_try (the `?`
//     operator), test_result_as_deref, test_result_as_deref_mut,
//     result_opt_conversions (transpose), result_try_trait_v2_branch
//   - const evaluation: result_const, result_const_mut, test_const_result
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using result = std2::expected<long, std2::string_view/static>;

// test_and_then is left out: and_then on an expected whose error type is a
// string_view/static is rejected inside std2.h ("the lifetime of 'self' must
// outlive /static"). The original's errors are &'static str.

using numbers = std2::expected<long, long>;
numbers ok(long v) safe { return .ok(v); }
numbers err(long e) safe { return .err(e); }

void test_impl_map() safe {
  CHECK(ok(1).map([](long x) safe { return x + 1; }) == ok(2));
  CHECK(err(1).map([](long x) safe { return x + 1; }) == err(1));
}

void test_impl_map_err() safe {
  CHECK(ok(1).map_err([](long x) safe { return x + 1; }) == ok(1));
  CHECK(err(1).map_err([](long x) safe { return x + 1; }) == err(2));
}

void test_unwrap_or() safe {
  result ok = .ok(100);
  result ok_err = .err("Err");

  CHECK_EQ(ok.unwrap_or(50), 100);
  CHECK_EQ(ok_err.unwrap_or(50), 50);
}

void test_expect_ok() safe {
  result ok = .ok(100);
  CHECK_EQ(ok.expect("Unexpected error"), 100);
}

int main() safe {
  test_impl_map();
  test_impl_map_err();
  test_unwrap_or();
  test_expect_ok();
  return 0;
}
