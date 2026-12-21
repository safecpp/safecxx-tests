// Translated from rust-lang/rust library/coretests/tests/option.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 12 of the file's 35 tests are translated: 9 here and 3 that panic in
// option.panic.cpp. Not translated:
//   - std2::optional has no such function: test_and, test_or,
//     test_unwrap_or_else, test_unwrap_unchecked, test_iter, test_mut_iter,
//     test_ord, test_collect, test_copied, test_cloned, test_try (the `?`
//     operator), test_option_as_deref, test_option_as_deref_mut,
//     test_replace, option_ext (str::find returns a position in std2),
//     zip_options, unzip_options, zip_unzip_roundtrip, as_slice
//   - const evaluation: option_const, option_const_mut,
//     const_get_or_insert_default, const_get_or_insert_with
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void test_get_ptr() safe {
  // The original boxes the literal 0; `box<long>(0)` is ambiguous in std2
  // between a value and a null pointer, so the value is named.
  long zero = 0;
  std2::box<long> x(zero);
  const long* addr_x = x.get();
  std2::optional<std2::box<long>> opt = .some(rel x);
  std2::box<long> y = (rel opt).or_panic();
  const long* addr_y = y.get();
  CHECK_EQ(addr_x, addr_y);
}

void test_get_str() safe {
  std2::string x("test");
  const char* addr_x = x.data();
  std2::optional<std2::string> opt = .some(rel x);
  std2::string y = (rel opt).or_panic();
  const char* addr_y = y.data();
  CHECK_EQ(addr_x, addr_y);
}

struct R {
  std2::rc<std2::ref_cell<long>> i;

  explicit R(std2::rc<std2::ref_cell<long>> i) safe : i(rel i) { }

  ~R() safe {
    long v = *i->borrow();
    auto cell = i->borrow_mut();
    *mut cell = v + 1;
  }
};

R r(std2::rc<std2::ref_cell<long>> i) safe {
  return R(rel i);
}

void test_get_resource() safe {
  std2::rc<std2::ref_cell<long>> i(std2::ref_cell<long>(0));
  {
    R x = r(cpy i);
    std2::optional<R> opt = .some(rel x);
    R _y = (rel opt).or_panic();
  }
  CHECK_EQ(*i->borrow(), 1);
}

// The original loops over an Option, which runs the body once for Some;
// std2::optional is not iterable, so the loop is an `if`.
void test_option_dance() safe {
  std2::optional<std2::tuple<>> x = .some(std2::tuple<>{});
  std2::optional<int> y = .some(5);
  int y2 = 0;
  if (x.is_some()) {
    y2 = mut y.take().or_panic();
  }
  CHECK_EQ(y2, 5);
  CHECK(y.is_none());
}

std2::optional<long> plus_one(long x) safe { return .some(x + 1); }
std2::optional<long> none_of(long) safe { return .none; }

void test_and_then() safe {
  std2::optional<long> x = .some(1);
  CHECK(x.and_then(plus_one) == std2::optional<long>(.some(2)));
  CHECK(x.and_then(none_of) == std2::optional<long>(.none));

  x = .none;
  CHECK(x.and_then(plus_one) == std2::optional<long>(.none));
  CHECK(x.and_then(none_of) == std2::optional<long>(.none));
}

std2::optional<long> two() safe { return .some(2); }
std2::optional<long> none() safe { return .none; }

void test_or_else() safe {
  std2::optional<long> x = .some(1);
  CHECK(x.or_else(two) == std2::optional<long>(.some(1)));
  CHECK(x.or_else(none) == std2::optional<long>(.some(1)));

  x = .none;
  CHECK(x.or_else(two) == std2::optional<long>(.some(2)));
  CHECK(x.or_else(none) == std2::optional<long>(.none));
}

void test_unwrap() safe {
  std2::optional<int> one = .some(1);
  CHECK_EQ(one.or_panic(), 1);
  std2::optional<std2::string> hello = .some(std2::string("hello"));
  std2::string s = (rel hello).or_panic();
  CHECK(s == std2::string_view("hello"));
}

void test_unwrap_or() safe {
  std2::optional<long> x = .some(1);
  CHECK_EQ(x.unwrap_or(2), 1);

  x = .none;
  CHECK_EQ(x.unwrap_or(2), 2);
}

struct Dtor/(a) {
  const std2::cell<long>^/a x;

  explicit Dtor(const std2::cell<long>^/a x) safe : x(x) { }

  ~Dtor() safe {
    x.set(x.get() - 1);
  }
};

template<class T>
T unwrap(std2::optional<T> o) safe {
  return match(rel o) -> T {
    .some(v) => rel v;
    .none => std2::panic("none");
  };
}

void test_unwrap_drop() safe {
  std2::cell<long> x(1);

  {
    std2::optional<Dtor> b = .some(Dtor(^const x));
    Dtor _c = unwrap(rel b);
  }

  CHECK_EQ(x.get(), 0);
}

int main() safe {
  test_get_ptr();
  test_get_str();
  test_get_resource();
  test_option_dance();
  test_and_then();
  test_or_else();
  test_unwrap();
  test_unwrap_or();
  test_unwrap_drop();
  return 0;
}
