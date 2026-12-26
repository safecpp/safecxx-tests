// std2::flat_set: insert, contains, remove, size / empty, clear, slice and iter
// in key order, ==, copies, and that every key is dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

// A key that compares by id alone.
struct tagged {
  int id;
  int tag;
  bool operator<(self const^, tagged const^ rhs) safe { return self->id < rhs->id; }
};

void empty_set() safe {
  std2::flat_set<int> s{};
  int k = 1;
  CHECK_EQ(s.size(), 0u);
  CHECK(s.empty());
  CHECK(!s.contains(k));
  CHECK(!mut s.remove(k));
  CHECK_EQ((*s.slice())~length, 0u);
  auto it = s.iter();
  CHECK(mut it.next().is_none());
  mut s.clear();
  CHECK(s.empty());
}

void insert() safe {
  std2::flat_set<int> s{};
  CHECK(mut s.insert(3));
  CHECK(mut s.insert(1));
  CHECK(!mut s.insert(3));
  CHECK_EQ(s.size(), 2u);
  CHECK(!s.empty());
  // The key already stored is the one kept.
  std2::flat_set<tagged> t{};
  CHECK(mut t.insert(tagged{1, 100}));
  CHECK(!mut t.insert(tagged{1, 200}));
  CHECK_EQ(t.slice()[0].tag, 100);
}

void contains_and_remove() safe {
  std2::flat_set<int> s{};
  for (int i = 0; i < 10; ++i) mut s.insert(i * 2);
  for (int i = 0; i < 10; ++i) {
    int present = i * 2;
    int absent = i * 2 + 1;
    CHECK(s.contains(present));
    CHECK(!s.contains(absent));
  }
  int below = -1;
  CHECK(!s.contains(below));
  int first = 0;
  int middle = 8;
  int last = 18;
  CHECK(mut s.remove(middle));
  CHECK(!mut s.remove(middle));
  CHECK(mut s.remove(first));
  CHECK(mut s.remove(last));
  CHECK(!mut s.remove(below));
  CHECK_EQ(s.size(), 7u);
  CHECK(!s.contains(middle));
  CHECK_EQ(s.slice()[0], 2);
  CHECK_EQ(s.slice()[6], 16);
}

void in_order() safe {
  std2::flat_set<int> s{};
  for (int i = 0; i < 50; ++i) mut s.insert((i * 37) % 50);
  CHECK_EQ(s.size(), 50u);
  const [int; dyn]^ keys = s.slice();
  for (std::size_t i = 0; i < 50; ++i) CHECK_EQ(keys[i], (int)i);
  int expected = 0;
  for (const int^ k : s.iter()) {
    CHECK_EQ(*k, expected);
    ++expected;
  }
  CHECK_EQ(expected, 50);
}

void equality() safe {
  std2::flat_set<int> a{};
  std2::flat_set<int> b{};
  CHECK(a == b);
  mut a.insert(1);
  mut a.insert(2);
  // Equal whatever the order of insertion.
  mut b.insert(2);
  CHECK(a != b);
  mut b.insert(1);
  CHECK(a == b);
  mut b.insert(3);
  CHECK(!(a == b));
}

void clear_and_copy() safe {
  std2::flat_set<std2::string> s{};
  mut s.insert(std2::string("b"));
  mut s.insert(std2::string("a"));
  std2::flat_set<std2::string> copy = cpy s;
  CHECK(copy == s);
  mut copy.insert(std2::string("c"));
  CHECK_EQ(s.size(), 2u);
  CHECK_EQ(copy.size(), 3u);
  mut s.clear();
  CHECK(s.empty());
  CHECK_EQ(copy.size(), 3u);
  CHECK(mut s.insert(std2::string("z")));
  CHECK(s.slice()[0] == std2::string_view("z"));
}

void drops() safe {
  {
    std2::flat_set<counted> s{};
    for (int i = 0; i < 5; ++i) mut s.insert(counted(i));
    CHECK_EQ(unit::live(), 5);
    // A key that is already there is dropped.
    CHECK(!mut s.insert(counted(3)));
    CHECK_EQ(unit::live(), 5);
    {
      counted key(1);
      CHECK(mut s.remove(key));
      CHECK(!mut s.remove(key));
    }
    CHECK_EQ(unit::live(), 4);
    {
      std2::flat_set<counted> copy = cpy s;
      CHECK_EQ(unit::live(), 8);
    }
    CHECK_EQ(unit::live(), 4);
    mut s.clear();
    CHECK_EQ(unit::live(), 0);
    mut s.insert(counted(9));
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  empty_set();
  insert();
  contains_and_remove();
  in_order();
  equality();
  clear_and_copy();
  drops();
  return 0;
}
