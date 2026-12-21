// std2::unordered_map's table: growth through several rehashes with removals
// in between, keys that all land in one bucket, reserve and bucket_count,
// and iteration, which visits every entry exactly once in some order.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

int value_or(std2::optional<const int^> v, int fallback) safe {
  return match(v) -> int { .some(x) => *x; .none => fallback; };
}

// Every key hashes alike, so the whole map is one bucket.
struct crowded {
  int id;
  bool operator==(self const^, crowded const^ rhs) safe { return self->id == rhs->id; }
};

template<>
struct std2::hash<crowded> {
  std::size_t operator()(self, const crowded^ k) noexcept safe { return 5; }
};

void grows_and_keeps_everything() safe {
  std2::unordered_map<int, int> m{};
  std::size_t rehashes = 0;
  std::size_t buckets = 0;
  for (int i = 0; i < 2000; ++i) {
    mut m.insert(i, i * i);
    if (m.bucket_count() != buckets) {
      // The table only grows, and there is a bucket for every entry.
      CHECK(m.bucket_count() > buckets);
      buckets = m.bucket_count();
      ++rehashes;
    }
    CHECK(m.bucket_count() >= m.size());
  }
  CHECK(rehashes >= 8);
  CHECK_EQ(m.size(), 2000u);
  for (int i = 0; i < 2000; ++i) CHECK_EQ(value_or(m.get(i), -1), i * i);
  int absent = 2000;
  CHECK(!m.contains_key(absent));
}

// Removals between the inserts that trigger each rehash.
void rehash_with_removals() safe {
  std2::unordered_map<int, int> m{};
  for (int round = 0; round < 12; ++round) {
    int base = round * 100;
    for (int i = 0; i < 100; ++i) mut m.insert(base + i, round);
    // Remove the odd keys of this round, and one key of every earlier round.
    for (int i = 1; i < 100; i += 2) CHECK(mut m.remove(base + i).is_some());
    for (int r = 0; r < round; ++r) {
      int key = r * 100 + round * 2;
      CHECK(mut m.remove(key).is_some());
    }
  }
  for (int round = 0; round < 12; ++round) {
    for (int i = 0; i < 100; ++i) {
      int key = round * 100 + i;
      bool removed_later = i % 2 == 0 && i / 2 > round && i / 2 < 12;
      bool expected = i % 2 == 0 && !removed_later;
      CHECK_EQ(m.contains_key(key), expected);
      if (expected) CHECK_EQ(value_or(m.get(key), -1), round);
    }
  }
}

void one_bucket() safe {
  std2::unordered_map<crowded, int> m{};
  for (int i = 0; i < 100; ++i) CHECK(mut m.insert(crowded{i}, i).is_none());
  CHECK_EQ(m.size(), 100u);
  for (int i = 0; i < 100; ++i) {
    crowded key{i};
    CHECK_EQ(value_or(m.get(key), -1), i);
  }
  crowded absent{100};
  CHECK(!m.contains_key(absent));
  CHECK(mut m.remove(absent).is_none());
  // Replace, then remove from the front, the middle and the end of the
  // bucket.
  CHECK_EQ(mut m.insert(crowded{50}, 500).or_panic(), 50);
  crowded first{0};
  crowded middle{50};
  crowded last{99};
  CHECK_EQ(mut m.remove(first).or_panic(), 0);
  CHECK_EQ(mut m.remove(middle).or_panic(), 500);
  CHECK_EQ(mut m.remove(last).or_panic(), 99);
  CHECK_EQ(m.size(), 97u);
  for (int i = 1; i < 99; ++i) {
    crowded key{i};
    CHECK_EQ(m.contains_key(key), i != 50);
  }
  std::size_t seen = 0;
  auto it = m.iter();
  for (;;) {
    auto e = mut it.next();
    if (e.is_none()) break;
    ++seen;
  }
  CHECK_EQ(seen, 97u);
}

void reserve() safe {
  std2::unordered_map<int, int> m{};
  mut m.reserve(1000);
  std::size_t buckets = m.bucket_count();
  CHECK(buckets >= 1000);
  // No rehash while the reserved number of entries goes in.
  for (int i = 0; i < 1000; ++i) mut m.insert(i, i);
  CHECK_EQ(m.bucket_count(), buckets);
  // Reserving less than there is changes nothing.
  mut m.reserve(10);
  CHECK_EQ(m.bucket_count(), buckets);
  for (int i = 0; i < 1000; ++i) CHECK_EQ(value_or(m.get(i), -1), i);
  // A small request still makes a usable table.
  std2::unordered_map<int, int> small{};
  mut small.reserve(1);
  CHECK(small.bucket_count() >= 1);
  mut small.reserve(0);
  mut small.insert(1, 1);
  int one = 1;
  CHECK(small.contains_key(one));
  // Reserving on a map with entries keeps them.
  std2::unordered_map<int, int> filled{};
  for (int i = 0; i < 10; ++i) mut filled.insert(i, i + 1);
  mut filled.reserve(500);
  CHECK(filled.bucket_count() >= 500);
  CHECK_EQ(filled.size(), 10u);
  for (int i = 0; i < 10; ++i) CHECK_EQ(value_or(filled.get(i), -1), i + 1);
}

void iteration_visits_each_once() safe {
  std2::unordered_map<int, int> m{};
  for (int i = 0; i < 300; ++i) mut m.insert(i, i * 3);
  for (int i = 0; i < 300; i += 3) mut m.remove(i);
  std2::vector<int> seen{};
  mut seen.resize(300, 0);
  std::size_t count = 0;
  auto it = m.iter();
  for (;;) {
    auto e = mut it.next();
    if (e.is_none()) break;
    const std2::map_entry<int, int>^ entry = (rel e).or_panic();
    CHECK_EQ(entry->value, entry->key * 3);
    mut seen[(std::size_t)entry->key] += 1;
    ++count;
  }
  CHECK_EQ(count, m.size());
  CHECK_EQ(count, 200u);
  for (int i = 0; i < 300; ++i) CHECK_EQ(seen[(std::size_t)i], i % 3 == 0 ? 0 : 1);
  // An exhausted iterator stays exhausted.
  CHECK(mut it.next().is_none());
  // Two iterators over one map are independent.
  auto a = m.iter();
  auto b = m.iter();
  int first = mut a.next().or_panic()->key;
  mut a.next();
  CHECK_EQ(mut b.next().or_panic()->key, first);
}

void drops_through_rehash() safe {
  {
    std2::unordered_map<counted, counted> m{};
    for (int i = 0; i < 300; ++i) {
      mut m.insert(counted(i), counted(-i));
      CHECK_EQ(unit::live(), 2 * (i + 1));
    }
    mut m.reserve(5000);
    CHECK_EQ(unit::live(), 600);
    for (int i = 0; i < 300; i += 2) {
      counted key(i);
      std2::optional<counted> gone = mut m.remove(key);
    }
    CHECK_EQ(unit::live(), 300);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  grows_and_keeps_everything();
  rehash_with_removals();
  one_bucket();
  reserve();
  iteration_visits_each_once();
  drops_through_rehash();
  return 0;
}
