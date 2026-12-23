// optional: as_ref, as_mut, unwrap_or_else, ok_or_else. expected: as_ref,
// as_mut, or_else, unwrap_or_else, ok_, err_. Each on both alternatives, and
// every value and error is dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using opt = std2::optional<counted>;
using result = std2::expected<counted, std2::string>;
using sv = std2::string_view;

opt some(int v) safe { return .some(counted(v)); }
result ok(int v) safe { return .ok(counted(v)); }
result err(sv text) safe { return .err(std2::string(text)); }

counted never() safe { std2::panic("called for a value"); }

void optional_borrows() safe {
  opt o = some(5);
  int before = unit::copies();
  // map on the borrow reads the value and leaves the optional as it was.
  CHECK_EQ(o.as_ref().map([](const counted^ c) safe { return c->value; }).or_panic(), 5);
  CHECK_EQ(o.as_ref().or_panic()->value, 5);
  CHECK(o.is_some());
  mut o.as_mut().or_panic()->value = 6;
  CHECK_EQ(o.as_ref().or_panic()->value, 6);
  CHECK_EQ(unit::copies(), before);

  opt none = .none;
  CHECK(none.as_ref().is_none());
  CHECK(mut none.as_mut().is_none());

  // An optional of a borrow: as_ref borrows the borrow.
  int n = 3;
  std2::optional<const int^> b = .some(^const n);
  CHECK_EQ(**b.as_ref().or_panic(), 3);
}

void optional_else() safe {
  CHECK_EQ(some(1).unwrap_or_else([]() safe { return counted(9); }).value, 1);
  CHECK_EQ(opt(.none).unwrap_or_else([]() safe { return counted(9); }).value, 9);
  // The callable runs only when there is no value.
  CHECK_EQ(some(1).unwrap_or_else(never).value, 1);

  auto r = some(2).ok_or_else([]() safe { return 7L; });
  CHECK_EQ((rel r).or_panic().value, 2);
  auto e = opt(.none).ok_or_else([]() safe { return 7L; });
  CHECK_EQ((rel e).err_or_panic(), 7L);
}

void expected_borrows() safe {
  result r = ok(5);
  CHECK_EQ(r.as_ref().or_panic()->value, 5);
  mut r.as_mut().or_panic()->value = 6;
  CHECK_EQ(r.as_ref().or_panic()->value, 6);
  CHECK(r.as_ref().is_ok());

  result e = err("bad");
  CHECK(e.as_ref().err_or_panic()->str() == sv("bad"));
  mut (mut e.as_mut()).err_or_panic()->append(sv("!"));
  CHECK(e.as_ref().err_or_panic()->str() == sv("bad!"));
}

void expected_else() safe {
  // or_else can change the type of the error.
  auto a = err("bad").or_else([](std2::string s) safe {
    return std2::expected<counted, std::size_t>(.err(s.size()));
  });
  CHECK_EQ((rel a).err_or_panic(), 3u);
  auto b = err("bad").or_else([](std2::string s) safe {
    return std2::expected<counted, std::size_t>(.ok(counted(4)));
  });
  CHECK_EQ((rel b).or_panic().value, 4);
  auto c = ok(1).or_else([](std2::string s) safe {
    return std2::expected<counted, std::size_t>(.err(s.size()));
  });
  CHECK_EQ((rel c).or_panic().value, 1);

  auto length = [](std2::string s) safe { return counted((int)s.size()); };
  CHECK_EQ(ok(1).unwrap_or_else(length).value, 1);
  CHECK_EQ(err("four").unwrap_or_else(length).value, 4);

  CHECK_EQ(ok(1).ok_().or_panic().value, 1);
  CHECK(err("bad").ok_().is_none());
  CHECK(ok(1).err_().is_none());
  CHECK(err("bad").err_().or_panic().str() == sv("bad"));
}

int main() safe {
  optional_borrows();
  optional_else();
  expected_borrows();
  expected_else();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
