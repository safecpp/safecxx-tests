// std2::pair and make_pair: members, construction, copy, ==, <.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void members() safe {
  std2::pair<int, std2::string> p(1, std2::string("one"));
  CHECK_EQ(p.first, 1);
  CHECK(p.second == std2::string_view("one"));
  mut p.first = 2;
  mut p.second += "!";
  CHECK_EQ(p.first, 2);
  CHECK_EQ(p.second.size(), 4u);
}

constexpr void make_pair() safe {
  auto p = std2::make_pair(3, 4.5);
  CHECK_EQ(p.first, 3);
  CHECK_EQ(p.second, 4.5);
}

// A copy copies both members and is independent; moving one relocates.
void copy_and_relocate() safe {
  {
    std2::pair<unit::counted, unit::counted> p(unit::counted(1), unit::counted(2));
    CHECK_EQ(unit::live(), 2);
    int before = unit::copies();
    std2::pair<unit::counted, unit::counted> q = cpy p;
    CHECK_EQ(unit::copies(), before + 2);
    CHECK_EQ(unit::live(), 4);
    mut q.first.value = 9;
    CHECK_EQ(p.first.value, 1);
    std2::pair<unit::counted, unit::counted> r = rel q;
    CHECK_EQ(unit::copies(), before + 2);
    CHECK_EQ(unit::live(), 4);
    CHECK_EQ(r.first.value, 9);
  }
  CHECK_EQ(unit::live(), 0);
}

constexpr void equality() safe {
  auto a = std2::make_pair(1, 2);
  auto b = std2::make_pair(1, 2);
  auto c = std2::make_pair(1, 3);
  auto d = std2::make_pair(0, 2);
  CHECK(a == b);
  CHECK(!(a == c));
  CHECK(!(a == d));
  CHECK(a != c);
  CHECK(!(a != b));
}

// Ordered by first, then second.
constexpr void ordering() safe {
  auto a = std2::make_pair(1, 2);
  auto b = std2::make_pair(1, 3);
  auto c = std2::make_pair(2, 0);
  CHECK(a < b);
  CHECK(!(b < a));
  CHECK(b < c);
  CHECK(a < c);
  CHECK(!(c < a));
  CHECK(!(a < a));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(make_pair);
ALSO_CONSTANT(equality);
ALSO_CONSTANT(ordering);

int main() safe {
  members();
  make_pair();
  copy_and_relocate();
  equality();
  ordering();
  return 0;
}
