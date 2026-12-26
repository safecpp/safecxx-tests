// std2::flat_map and map_entry: construction, size / empty, insert (a new key
// and an existing one), contains_key, get, get_mut, remove, clear and
// copies, on empty and non-empty maps, and that every key and value is
// dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

int value_or(std2::optional<const int^> v, int fallback) safe {
  return match(v) -> int { .some(x) => *x; .none => fallback; };
}

// A key that compares by id alone, so two equal keys can be told apart.
struct tagged {
  int id;
  int tag;
  bool operator<(self const^, tagged const^ rhs) safe { return self->id < rhs->id; }
};

void entry() safe {
  std2::map_entry<int, std2::string> e(1, std2::string("one"));
  CHECK_EQ(e.key, 1);
  CHECK(e.value == std2::string_view("one"));
  std2::map_entry<int, std2::string> copy = cpy e;
  mut copy.value += "!";
  CHECK_EQ(e.value.size(), 3u);
  CHECK_EQ(copy.value.size(), 4u);
  CHECK_EQ(copy.key, 1);
}

void empty_map() safe {
  std2::flat_map<int, int> m{};
  int k = 1;
  CHECK_EQ(m.size(), 0u);
  CHECK(m.empty());
  CHECK(!m.contains_key(k));
  CHECK(m.get(k).is_none());
  CHECK(mut m.get_mut(k).is_none());
  CHECK(mut m.remove(k).is_none());
  CHECK_EQ((*m.entries())~length, 0u);
  mut m.clear();
  CHECK(m.empty());
}

void insert_new_and_existing() safe {
  std2::flat_map<int, int> m{};
  CHECK(mut m.insert(2, 20).is_none());
  CHECK(mut m.insert(1, 10).is_none());
  CHECK_EQ(m.size(), 2u);
  CHECK(!m.empty());
  // An existing key: the value is replaced and the old one returned.
  CHECK_EQ(mut m.insert(2, 22).or_panic(), 20);
  CHECK_EQ(m.size(), 2u);
  int two = 2;
  CHECK_EQ(value_or(m.get(two), -1), 22);
}

void insert_keeps_stored_key() safe {
  std2::flat_map<tagged, int> m{};
  mut m.insert(tagged{1, 100}, 1);
  CHECK_EQ(mut m.insert(tagged{1, 200}, 2).or_panic(), 1);
  CHECK_EQ(m.size(), 1u);
  CHECK_EQ(m.entries()[0].key.tag, 100);
  CHECK_EQ(m.entries()[0].value, 2);
}

void lookup() safe {
  std2::flat_map<int, int> m{};
  for (int i = 0; i < 10; ++i) mut m.insert(i * 2, i);
  for (int i = 0; i < 10; ++i) {
    int present = i * 2;
    int absent = i * 2 + 1;
    CHECK(m.contains_key(present));
    CHECK(!m.contains_key(absent));
    CHECK_EQ(value_or(m.get(present), -1), i);
    CHECK(m.get(absent).is_none());
  }
  int below = -1;
  int above = 100;
  CHECK(m.get(below).is_none());
  CHECK(m.get(above).is_none());
}

void get_mut() safe {
  std2::flat_map<int, int> m{};
  mut m.insert(1, 10);
  int one = 1;
  int two = 2;
  int^ v = mut m.get_mut(one).or_panic();
  *v += 5;
  CHECK_EQ(value_or(m.get(one), -1), 15);
  CHECK(mut m.get_mut(two).is_none());
}

void remove() safe {
  std2::flat_map<int, int> m{};
  for (int i = 1; i <= 5; ++i) mut m.insert(i, i * 10);
  int first = 1;
  int middle = 3;
  int last = 5;
  int missing = 9;
  CHECK_EQ(mut m.remove(middle).or_panic(), 30);
  CHECK(mut m.remove(middle).is_none());
  CHECK(mut m.remove(missing).is_none());
  CHECK_EQ(mut m.remove(first).or_panic(), 10);
  CHECK_EQ(mut m.remove(last).or_panic(), 50);
  CHECK_EQ(m.size(), 2u);
  CHECK_EQ(m.entries()[0].key, 2);
  CHECK_EQ(m.entries()[1].key, 4);
  // A removed key can be inserted again.
  CHECK(mut m.insert(3, 33).is_none());
  CHECK_EQ(m.entries()[1].value, 33);
}

void clear_and_reuse() safe {
  std2::flat_map<int, int> m{};
  for (int i = 0; i < 20; ++i) mut m.insert(i, i);
  mut m.clear();
  CHECK(m.empty());
  int k = 3;
  CHECK(!m.contains_key(k));
  CHECK(mut m.insert(3, 4).is_none());
  CHECK_EQ(m.size(), 1u);
}

void copy_is_independent() safe {
  std2::flat_map<int, std2::string> m{};
  mut m.insert(1, std2::string("one"));
  std2::flat_map<int, std2::string> copy = cpy m;
  mut copy.insert(2, std2::string("two"));
  int one = 1;
  std2::string^ value = mut copy.get_mut(one).or_panic();
  value.append("!");
  CHECK_EQ(m.size(), 1u);
  CHECK_EQ(copy.size(), 2u);
  CHECK_EQ(m.get(one).or_panic().size(), 3u);
  CHECK_EQ(copy.get(one).or_panic().size(), 4u);
}

void string_keys() safe {
  std2::flat_map<std2::string, int> m{};
  mut m.insert(std2::string("pear"), 1);
  mut m.insert(std2::string("apple"), 2);
  mut m.insert(std2::string("fig"), 3);
  std2::string fig("fig");
  std2::string kiwi("kiwi");
  CHECK_EQ(value_or(m.get(fig), -1), 3);
  CHECK(!m.contains_key(kiwi));
  CHECK(m.entries()[0].key == std2::string_view("apple"));
  CHECK(m.entries()[2].key == std2::string_view("pear"));
}

void drops() safe {
  {
    std2::flat_map<counted, counted> m{};
    for (int i = 0; i < 6; ++i) mut m.insert(counted(i), counted(i * 10));
    CHECK_EQ(unit::live(), 12);
    {
      // Replacing: the new key is dropped, the old value comes back.
      std2::optional<counted> old = mut m.insert(counted(2), counted(99));
      CHECK_EQ(unit::live(), 13);
      CHECK_EQ((rel old).or_panic().value, 20);
    }
    CHECK_EQ(unit::live(), 12);
    {
      counted key(4);
      std2::optional<counted> gone = mut m.remove(key);
      // The stored key is dropped; the value is handed over.
      CHECK_EQ(unit::live(), 12);
      CHECK(gone.is_some());
    }
    CHECK_EQ(unit::live(), 10);
    {
      counted missing(77);
      CHECK(mut m.remove(missing).is_none());
      CHECK(m.get(missing).is_none());
    }
    CHECK_EQ(unit::live(), 10);
    {
      int before = unit::copies();
      std2::flat_map<counted, counted> copy = cpy m;
      CHECK_EQ(unit::copies(), before + 10);
      CHECK_EQ(unit::live(), 20);
      mut copy.clear();
      CHECK_EQ(unit::live(), 10);
    }
    CHECK_EQ(unit::live(), 10);
    // Relocating a map moves nothing.
    std2::flat_map<counted, counted> moved = rel m;
    CHECK_EQ(unit::live(), 10);
    CHECK_EQ(moved.size(), 5u);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  entry();
  empty_map();
  insert_new_and_existing();
  insert_keeps_stored_key();
  lookup();
  get_mut();
  remove();
  clear_and_reuse();
  copy_is_independent();
  string_keys();
  drops();
  return 0;
}
