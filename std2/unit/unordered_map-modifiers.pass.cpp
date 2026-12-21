// std2::unordered_map: construction, size / empty, insert (a new key and an
// existing one), contains_key, get, get_mut, remove, clear and copies, on
// empty and non-empty maps, and that every key and value is dropped exactly
// once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

int value_or(std2::optional<const int^> v, int fallback) safe {
  return match(v) -> int { .some(x) => *x; .none => fallback; };
}

// A key that compares and hashes by id alone, so two equal keys can be told
// apart.
struct tagged {
  int id;
  int tag;
  bool operator==(self const^, tagged const^ rhs) safe { return self->id == rhs->id; }
};

template<>
struct std2::hash<tagged> {
  std::size_t operator()(self, const tagged^ k) noexcept safe { return std2::hash<int>()(k->id); }
};

void empty_map() safe {
  std2::unordered_map<int, int> m{};
  int k = 1;
  // Every query works before the first insert makes any buckets.
  CHECK_EQ(m.size(), 0u);
  CHECK(m.empty());
  CHECK_EQ(m.bucket_count(), 0u);
  CHECK(!m.contains_key(k));
  CHECK(m.get(k).is_none());
  CHECK(mut m.get_mut(k).is_none());
  CHECK(mut m.remove(k).is_none());
  auto it = m.iter();
  CHECK(mut it.next().is_none());
  mut m.clear();
  CHECK(m.empty());
}

void insert_new_and_existing() safe {
  std2::unordered_map<int, int> m{};
  CHECK(mut m.insert(2, 20).is_none());
  CHECK(mut m.insert(1, 10).is_none());
  CHECK_EQ(m.size(), 2u);
  CHECK(!m.empty());
  CHECK_EQ(mut m.insert(2, 22).or_panic(), 20);
  CHECK_EQ(m.size(), 2u);
  int two = 2;
  CHECK_EQ(value_or(m.get(two), -1), 22);
}

void insert_keeps_stored_key() safe {
  std2::unordered_map<tagged, int> m{};
  mut m.insert(tagged{1, 100}, 1);
  CHECK_EQ(mut m.insert(tagged{1, 200}, 2).or_panic(), 1);
  CHECK_EQ(m.size(), 1u);
  auto it = m.iter();
  const std2::map_entry<tagged, int>^ e = mut it.next().or_panic();
  CHECK_EQ(e->key.tag, 100);
  CHECK_EQ(e->value, 2);
}

void lookup() safe {
  std2::unordered_map<int, int> m{};
  for (int i = 0; i < 50; ++i) mut m.insert(i * 2, i);
  for (int i = 0; i < 50; ++i) {
    int present = i * 2;
    int absent = i * 2 + 1;
    CHECK(m.contains_key(present));
    CHECK(!m.contains_key(absent));
    CHECK_EQ(value_or(m.get(present), -1), i);
    CHECK(m.get(absent).is_none());
  }
  // Negative keys and the extremes of the type.
  mut m.insert(-1, 7);
  mut m.insert(2147483647, 8);
  mut m.insert(-2147483647 - 1, 9);
  int a = -1;
  int b = 2147483647;
  int c = -2147483647 - 1;
  CHECK_EQ(value_or(m.get(a), -1), 7);
  CHECK_EQ(value_or(m.get(b), -1), 8);
  CHECK_EQ(value_or(m.get(c), -1), 9);
}

void get_mut() safe {
  std2::unordered_map<int, int> m{};
  mut m.insert(1, 10);
  int one = 1;
  int two = 2;
  int^ v = mut m.get_mut(one).or_panic();
  *v += 5;
  CHECK_EQ(value_or(m.get(one), -1), 15);
  CHECK(mut m.get_mut(two).is_none());
}

void remove() safe {
  std2::unordered_map<int, int> m{};
  for (int i = 1; i <= 5; ++i) mut m.insert(i, i * 10);
  int three = 3;
  int missing = 9;
  CHECK_EQ(mut m.remove(three).or_panic(), 30);
  CHECK(mut m.remove(three).is_none());
  CHECK(mut m.remove(missing).is_none());
  CHECK_EQ(m.size(), 4u);
  CHECK(!m.contains_key(three));
  // A removed key can be inserted again.
  CHECK(mut m.insert(3, 33).is_none());
  CHECK_EQ(value_or(m.get(three), -1), 33);
  // Removing everything leaves a usable, empty map.
  for (int i = 1; i <= 5; ++i) CHECK(mut m.remove(i).is_some());
  CHECK(m.empty());
  CHECK(!m.contains_key(three));
  CHECK(mut m.insert(3, 1).is_none());
}

void clear_keeps_buckets() safe {
  std2::unordered_map<int, int> m{};
  for (int i = 0; i < 20; ++i) mut m.insert(i, i);
  std::size_t buckets = m.bucket_count();
  mut m.clear();
  CHECK(m.empty());
  CHECK_EQ(m.bucket_count(), buckets);
  int k = 3;
  CHECK(!m.contains_key(k));
  auto it = m.iter();
  CHECK(mut it.next().is_none());
  CHECK(mut m.insert(3, 4).is_none());
  CHECK_EQ(m.size(), 1u);
}

void copy_is_independent() safe {
  std2::unordered_map<std2::string, std2::string> m{};
  mut m.insert(std2::string("k"), std2::string("one"));
  std2::unordered_map<std2::string, std2::string> copy = cpy m;
  mut copy.insert(std2::string("j"), std2::string("two"));
  std2::string k("k");
  std2::string^ value = mut copy.get_mut(k).or_panic();
  value.append("!");
  CHECK_EQ(m.size(), 1u);
  CHECK_EQ(copy.size(), 2u);
  CHECK_EQ(m.get(k).or_panic().size(), 3u);
  CHECK_EQ(copy.get(k).or_panic().size(), 4u);
}

void string_keys() safe {
  std2::unordered_map<std2::string, int> m{};
  mut m.insert(std2::string("pear"), 1);
  mut m.insert(std2::string("apple"), 2);
  mut m.insert(std2::string(""), 3);
  std2::string apple("apple");
  std2::string empty{};
  std2::string kiwi("kiwi");
  CHECK_EQ(value_or(m.get(apple), -1), 2);
  CHECK_EQ(value_or(m.get(empty), -1), 3);
  CHECK(!m.contains_key(kiwi));
}

void drops() safe {
  {
    std2::unordered_map<counted, counted> m{};
    for (int i = 0; i < 40; ++i) mut m.insert(counted(i), counted(i * 10));
    // Growing the table relocated the entries without copying or dropping.
    CHECK_EQ(unit::live(), 80);
    {
      std2::optional<counted> old = mut m.insert(counted(2), counted(99));
      CHECK_EQ(unit::live(), 81);
      CHECK_EQ((rel old).or_panic().value, 20);
    }
    CHECK_EQ(unit::live(), 80);
    {
      counted key(4);
      std2::optional<counted> gone = mut m.remove(key);
      CHECK_EQ(unit::live(), 80);
      CHECK(gone.is_some());
    }
    CHECK_EQ(unit::live(), 78);
    {
      counted missing(777);
      CHECK(mut m.remove(missing).is_none());
      CHECK(m.get(missing).is_none());
    }
    CHECK_EQ(unit::live(), 78);
    {
      int before = unit::copies();
      std2::unordered_map<counted, counted> copy = cpy m;
      CHECK_EQ(unit::copies(), before + 78);
      CHECK_EQ(unit::live(), 156);
      mut copy.clear();
      CHECK_EQ(unit::live(), 78);
    }
    std2::unordered_map<counted, counted> moved = rel m;
    CHECK_EQ(unit::live(), 78);
    CHECK_EQ(moved.size(), 39u);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  empty_map();
  insert_new_and_existing();
  insert_keeps_stored_key();
  lookup();
  get_mut();
  remove();
  clear_keeps_buckets();
  copy_is_independent();
  string_keys();
  drops();
  return 0;
}
