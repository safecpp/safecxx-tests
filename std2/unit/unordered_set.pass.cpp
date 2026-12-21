// std2::unordered_set: insert, contains, remove, size / empty, clear,
// reserve, iter (every key once, in some order), copies, and that every key
// is dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

// A key that compares and hashes by id alone.
struct tagged {
  int id;
  int tag;
  bool operator==(self const^, tagged const^ rhs) safe { return self->id == rhs->id; }
};

template<>
struct std2::hash<tagged> {
  std::size_t operator()(self, const tagged^ k) noexcept safe { return std2::hash<int>()(k->id); }
};

void empty_set() safe {
  std2::unordered_set<int> s{};
  int k = 1;
  CHECK_EQ(s.size(), 0u);
  CHECK(s.empty());
  CHECK(!s.contains(k));
  CHECK(!mut s.remove(k));
  auto it = s.iter();
  CHECK(mut it.next().is_none());
  mut s.clear();
  CHECK(s.empty());
}

void insert() safe {
  std2::unordered_set<int> s{};
  CHECK(mut s.insert(3));
  CHECK(mut s.insert(1));
  CHECK(!mut s.insert(3));
  CHECK_EQ(s.size(), 2u);
  CHECK(!s.empty());
  // The key already stored is the one kept.
  std2::unordered_set<tagged> t{};
  CHECK(mut t.insert(tagged{1, 100}));
  CHECK(!mut t.insert(tagged{1, 200}));
  auto it = t.iter();
  CHECK_EQ(mut it.next().or_panic()->tag, 100);
}

void contains_and_remove() safe {
  std2::unordered_set<int> s{};
  for (int i = 0; i < 500; ++i) mut s.insert(i * 2);
  CHECK_EQ(s.size(), 500u);
  for (int i = 0; i < 500; ++i) {
    int present = i * 2;
    int absent = i * 2 + 1;
    CHECK(s.contains(present));
    CHECK(!s.contains(absent));
  }
  for (int i = 0; i < 500; i += 2) {
    int key = i * 2;
    CHECK(mut s.remove(key));
    CHECK(!mut s.remove(key));
  }
  CHECK_EQ(s.size(), 250u);
  for (int i = 0; i < 500; ++i) {
    int key = i * 2;
    CHECK_EQ(s.contains(key), i % 2 == 1);
  }
}

void iteration() safe {
  std2::unordered_set<int> s{};
  for (int i = 0; i < 100; ++i) mut s.insert(i);
  std2::vector<int> seen{};
  mut seen.resize(100, 0);
  std::size_t count = 0;
  auto it = s.iter();
  for (;;) {
    auto k = mut it.next();
    if (k.is_none()) break;
    mut seen[(std::size_t)*(rel k).or_panic()] += 1;
    ++count;
  }
  CHECK_EQ(count, 100u);
  for (std::size_t i = 0; i < 100; ++i) CHECK_EQ(seen[i], 1);
  CHECK(mut it.next().is_none());
}

void reserve_and_clear() safe {
  std2::unordered_set<std2::string> s{};
  mut s.reserve(100);
  mut s.insert(std2::string("b"));
  mut s.insert(std2::string("a"));
  std2::unordered_set<std2::string> copy = cpy s;
  mut copy.insert(std2::string("c"));
  CHECK_EQ(s.size(), 2u);
  CHECK_EQ(copy.size(), 3u);
  mut s.clear();
  CHECK(s.empty());
  std2::string a("a");
  CHECK(!s.contains(a));
  CHECK(copy.contains(a));
  CHECK(mut s.insert(std2::string("a")));
  CHECK(s.contains(a));
}

void drops() safe {
  {
    std2::unordered_set<counted> s{};
    for (int i = 0; i < 50; ++i) mut s.insert(counted(i));
    CHECK_EQ(unit::live(), 50);
    // A key that is already there is dropped.
    CHECK(!mut s.insert(counted(3)));
    CHECK_EQ(unit::live(), 50);
    {
      counted key(1);
      CHECK(mut s.remove(key));
      CHECK(!mut s.remove(key));
    }
    CHECK_EQ(unit::live(), 49);
    {
      std2::unordered_set<counted> copy = cpy s;
      CHECK_EQ(unit::live(), 98);
    }
    CHECK_EQ(unit::live(), 49);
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
  iteration();
  reserve_and_clear();
  drops();
  return 0;
}
