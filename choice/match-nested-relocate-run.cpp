// A match arm can itself be a match that relocates out of another operand:
// the payloads of both are moved into the result, and each is destroyed
// exactly once on every path.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../std2/unit/Inputs/check.h"

#feature on safety

template<class A, class B>
std2::optional<std2::pair<A, B>> both(std2::optional<A> a, std2::optional<B> b) safe {
  return match (rel a) -> std2::optional<std2::pair<A, B>> {
    .some(x) => match (rel b) -> std2::optional<std2::pair<A, B>> {
      .some(y) => .some(std2::pair<A, B>(rel x, rel y));
      .none => .none;
    };
    .none => .none;
  };
}

int main() safe {
  using opt_s = std2::optional<std2::string>;
  using opt_c = std2::optional<unit::counted>;
  {
    auto r = both(opt_s(.some(std2::string("left"))), opt_c(.some(unit::counted(5))));
    CHECK(r.is_some());
    auto p = (rel r).or_panic();
    CHECK_EQ(p.first.size(), 4u);
    CHECK_EQ(p.second.value, 5);
  }
  CHECK_EQ(unit::live(), 0);
  {
    auto r = both(opt_s(.some(std2::string("left"))), opt_c(.none));
    CHECK(r.is_none());
    auto q = both(opt_c(.none), opt_s(.some(std2::string("right"))));
    CHECK(q.is_none());
    auto t = both(opt_c(.some(unit::counted(1))), opt_c(.none));
    CHECK(t.is_none());
  }
  CHECK_EQ(unit::live(), 0);
  return 0;
}
