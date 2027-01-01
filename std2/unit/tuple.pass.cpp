// Tuples: the built-in tuple types, whose members are read and written by
// position and which relocate as a whole and member by member; and
// std2::tuple, the library struct with one member per type.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"
#include <type_traits>

#feature on safety

static_assert(std::is_same_v<decltype((1, 2.5)), (int, double)>);
static_assert(!std::is_same_v<(int, double), (double, int)>);
static_assert(sizeof((int, double)) == sizeof(std2::tuple<int, double>));

(int, std2::string) make(int n) safe {
  return (n, std2::to_string(n));
}

constexpr void members() safe {
  (int, double) t = (1, 2.5);
  CHECK_EQ(t.0, 1);
  CHECK_EQ(t.1, 2.5);
  mut t.0 = 7;
  t.1 = 0.5;
  CHECK_EQ(t.0, 7);
  CHECK_EQ(t.1, 0.5);
  (int, double) same = t;
  CHECK_EQ(same.0, 7);
  mut same.0 = 8;
  CHECK_EQ(t.0, 7);
  (int, ) one = (4, );
  CHECK_EQ(one.0, 4);
}

void returned_and_nested() safe {
  auto t = make(12);
  CHECK_EQ(t.0, 12);
  CHECK(t.1 == std2::string_view("12"));
  ((int, int), std2::string) nested = ((1, 2), std2::string("x"));
  CHECK_EQ(nested.0.1, 2);
  CHECK_EQ(nested.1.size(), 1u);
}

void relocation() safe {
  {
    (unit::counted, unit::counted) t = (unit::counted(1), unit::counted(2));
    CHECK_EQ(unit::live(), 2);
    int before = unit::copies();
    // The whole tuple.
    (unit::counted, unit::counted) moved = rel t;
    CHECK_EQ(unit::live(), 2);
    // One member: the other is still dropped with the tuple.
    unit::counted first = rel moved.0;
    CHECK_EQ(first.value, 1);
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(unit::copies(), before);
  }
  CHECK_EQ(unit::live(), 0);
  {
    std2::vector<(int, unit::counted)> v { };
    mut v.push_back((1, unit::counted(10)));
    mut v.push_back((2, unit::counted(20)));
    CHECK_EQ(v[1].1.value, 20);
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
}

// std2::tuple holds one member per type, in order. Its members have no
// names to write, so a tuple of it is made, copied and relocated whole.
void library_tuple() safe {
  std2::tuple<int, double> t { 1, 2.5 };
  std2::tuple<int, double> copy = t;
  std2::tuple<int, double> zero { };
  std2::tuple<> empty { };
  CHECK_EQ(sizeof(t), sizeof(copy));
  CHECK(sizeof(empty) >= 1u);
  {
    std2::tuple<unit::counted, unit::counted> owned { unit::counted(1), unit::counted(2) };
    CHECK_EQ(unit::live(), 2);
    std2::tuple<unit::counted, unit::counted> moved = rel owned;
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(members);

int main() safe {
  library_tuple();
  members();
  returned_and_nested();
  relocation();
  return 0;
}
