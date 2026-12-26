// std2::flat_map in key order: entries, iter, first, last, lower_bound,
// upper_bound and for_each, whatever order the keys were inserted in, on
// empty, one-entry and larger maps.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

std2::flat_map<int, int> tens() safe {
  std2::flat_map<int, int> m{};
  mut m.insert(20, 2);
  mut m.insert(30, 3);
  mut m.insert(10, 1);
  return rel m;
}

void entries_are_sorted() safe {
  std2::flat_map<int, int> m{};
  // A fixed scramble of 0..99.
  for (int i = 0; i < 100; ++i) mut m.insert((i * 37) % 100, i);
  CHECK_EQ(m.size(), 100u);
  const [std2::map_entry<int, int>; dyn]^ e = m.entries();
  CHECK_EQ((*e)~length, 100u);
  for (std::size_t i = 0; i < 100; ++i) {
    CHECK_EQ(e[i].key, (int)i);
    CHECK_EQ((e[i].value * 37) % 100, (int)i);
  }
}

void iter() safe {
  std2::flat_map<int, int> m = tens();
  auto it = m.iter();
  CHECK_EQ(mut it.next().or_panic()->key, 10);
  CHECK_EQ(mut it.next().or_panic()->key, 20);
  const std2::map_entry<int, int>^ last = mut it.next().or_panic();
  CHECK_EQ(last->key, 30);
  CHECK_EQ(last->value, 3);
  CHECK(mut it.next().is_none());
  int order = 0;
  for (const std2::map_entry<int, int>^ entry : m.iter()) order = order * 100 + entry->key;
  CHECK_EQ(order, 102030);
  std2::flat_map<int, int> empty{};
  auto none = empty.iter();
  CHECK(mut none.next().is_none());
}

void first_and_last() safe {
  std2::flat_map<int, int> empty{};
  CHECK(empty.first().is_none());
  CHECK(empty.last().is_none());
  std2::flat_map<int, int> one{};
  mut one.insert(5, 50);
  CHECK_EQ(one.first().or_panic()->key, 5);
  CHECK_EQ(one.last().or_panic()->value, 50);
  std2::flat_map<int, int> m = tens();
  CHECK_EQ(m.first().or_panic()->key, 10);
  CHECK_EQ(m.first().or_panic()->value, 1);
  CHECK_EQ(m.last().or_panic()->key, 30);
  CHECK_EQ(m.last().or_panic()->value, 3);
}

void bounds() safe {
  std2::flat_map<int, int> m = tens();
  int keys[7] { 5, 10, 15, 20, 25, 30, 35 };
  std::size_t lower[7] { 0, 0, 1, 1, 2, 2, 3 };
  std::size_t upper[7] { 0, 1, 1, 2, 2, 3, 3 };
  for (int i = 0; i < 7; ++i) {
    CHECK_EQ(m.lower_bound(keys[i]), lower[i]);
    CHECK_EQ(m.upper_bound(keys[i]), upper[i]);
  }
  // The entries from one key up to another.
  int from = 15;
  int to = 30;
  std::size_t b = m.lower_bound(from);
  std::size_t e = m.upper_bound(to);
  CHECK_EQ(e - b, 2u);
  CHECK_EQ(m.entries()[b].key, 20);
  CHECK_EQ(m.entries()[e - 1].key, 30);
  std2::flat_map<int, int> empty{};
  CHECK_EQ(empty.lower_bound(from), 0u);
  CHECK_EQ(empty.upper_bound(from), 0u);
}

void for_each() safe {
  std2::flat_map<int, int> m = tens();
  // In key order, with the value open to change.
  std2::cell<int> order(0);
  mut m.for_each([seen = ^const order](const int^ key, int^ value) safe {
    seen.set(seen.get() * 100 + *key);
    *value += *key;
  });
  CHECK_EQ(order.get(), 102030);
  CHECK_EQ(m.entries()[0].value, 11);
  CHECK_EQ(m.entries()[1].value, 22);
  CHECK_EQ(m.entries()[2].value, 33);
  std2::flat_map<int, int> empty{};
  mut empty.for_each([](const int^ key, int^ value) safe { std2::panic("called on an empty map"); });
}

void for_each_strings() safe {
  std2::flat_map<std2::string, std2::string> m{};
  mut m.insert(std2::string("b"), std2::string("2"));
  mut m.insert(std2::string("a"), std2::string("1"));
  mut m.for_each([](const std2::string^ key, std2::string^ value) safe {
    value.append(key.str());
  });
  CHECK(m.entries()[0].value == std2::string_view("1a"));
  CHECK(m.entries()[1].value == std2::string_view("2b"));
}

int main() safe {
  entries_are_sorted();
  iter();
  first_and_last();
  bounds();
  for_each();
  for_each_strings();
  return 0;
}
