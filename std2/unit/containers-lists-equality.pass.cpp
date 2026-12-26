// The containers built from a braced list, their `==`, and the mutable
// iterator of deque in a ranged-for.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using namespace std2::literals;

void deques() safe {
  std2::deque<int> d{1, 2, 3};
  CHECK_EQ(d.size(), 3u);
  CHECK_EQ(d[0], 1);
  CHECK_EQ(d[2], 3);
  std2::deque<int> e{};
  mut e.push_front(2);
  mut e.push_front(1);
  CHECK(!(d == e));
  mut e.push_back(3);
  CHECK(d == e);
  mut e.push_back(4);
  CHECK(d != e);

  std2::deque<std2::string> s{"a"s2, "b"s2};
  CHECK(*s.back() == "b"sv2);
  std2::deque<std2::string> t = {"a"s2, "b"s2};
  CHECK(s == t);
}

void deque_iterators() safe {
  // A buffer that wraps around.
  std2::deque<int> d{3, 4};
  mut d.push_front(2);
  mut d.push_front(1);
  for (int^ x : mut d.iter()) *x *= 10;
  CHECK(d == std2::deque<int>{10, 20, 30, 40});

  {
    auto it = mut d.iter();
    *(mut it.next()).or_panic() = 1;
    for (int^ x : mut it) *x += 1;
    CHECK(mut it.next().is_none());
  }
  CHECK(d == std2::deque<int>{1, 21, 31, 41});
}

template<template<class...> class Map>
void maps() safe {
  Map<int, int> m{{2, 20}, {1, 10}, {2, 22}};
  CHECK_EQ(m.size(), 2u);
  CHECK_EQ(*m.get(1).or_panic(), 10);
  CHECK_EQ(*m.get(2).or_panic(), 22);

  Map<int, int> n{};
  CHECK(m != n);
  mut n.insert(1, 10);
  mut n.insert(2, 20);
  CHECK(m != n);
  mut n.insert(2, 22);
  CHECK(m == n);
  mut n.remove(1);
  mut n.insert(3, 10);
  CHECK(m != n);

  Map<std2::string, std2::string> s{{"k"s2, "v"s2}, {"j"s2, "w"s2}};
  CHECK_EQ(s.size(), 2u);
  CHECK(*s.get("k"sv2).or_panic() == "v"sv2);
}

template<template<class...> class Set>
void sets() safe {
  Set<int> s{3, 1, 2, 3};
  CHECK_EQ(s.size(), 3u);
  CHECK(s.contains(1));
  Set<int> t{2, 3, 1};
  CHECK(s == t);
  mut t.remove(1);
  CHECK(s != t);
  mut t.insert(4);
  CHECK(s != t);

  Set<std2::string> w{"b"s2, "a"s2};
  CHECK(w.contains("a"sv2));
}

// Elements the list still holds are destroyed once, as are replaced ones.
void owned() safe {
  {
    std2::deque<unit::counted> d{unit::counted(1), unit::counted(2)};
    CHECK_EQ(d.size(), 2u);
  }
  std2::map<int, std2::string> m{{1, "the first value, too long for a small buffer"s2}, {1, "the last value, too long for a small buffer"s2}};
  CHECK_EQ(m.size(), 1u);
}

void small_members() safe {
  std2::queue<int> q{};
  mut q.push(1);
  mut q.push(2);
  mut q.clear();
  CHECK(q.empty());
  mut q.push(3);
  CHECK_EQ(*q.front(), 3);

  std2::unordered_set<int> s{1, 2, 3};
  CHECK(s.bucket_count() >= 3);
}

int main() safe {
  deques();
  deque_iterators();
  maps<std2::map>();
  maps<std2::flat_map>();
  maps<std2::unordered_map>();
  sets<std2::set>();
  sets<std2::flat_set>();
  sets<std2::unordered_set>();
  owned();
  small_members();
}
