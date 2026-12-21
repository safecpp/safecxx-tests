// Every std2 container and a slice is the range of a ranged-for. vector,
// deque and a slice in each of its forms (shared, mutable and, except a
// slice, by value); map, set, unordered_map and unordered_set shared and by
// value. Consuming loops relocate the elements out once each; one stopped
// early drops the rest, which the sanitizers check.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::string;
using std2::string_view;

static_assert(impl<[int; dyn], std2::make_iter>);
static_assert(impl<std2::deque<int>, std2::make_iter>);
static_assert(impl<std2::map<int, int>, std2::make_iter>);
static_assert(impl<std2::set<int>, std2::make_iter>);
static_assert(impl<std2::unordered_map<int, int>, std2::make_iter>);
static_assert(impl<std2::unordered_set<int>, std2::make_iter>);

void slices() safe {
  std2::vector<int> v{1, 2, 3};
  [int; dyn]^ s = mut v.slice();
  for (int^ e : s) *e *= 10;
  int sum = 0;
  for (const int^ e : v.slice()) sum += *e;
  CHECK_EQ(sum, 60);

  const [int; dyn]^ part = std2::subslice(v.slice(), 1, 3);
  sum = 0;
  for (const int^ e : part) sum += *e;
  CHECK_EQ(sum, 50);

  for (int^ e : mut v.slice()) *e += 1;
  CHECK_EQ(v[0], 11);

  int arr[3] { 4, 5, 6 };
  const [int; dyn]^ as = arr;
  sum = 0;
  for (const int^ e : as) sum += *e;
  CHECK_EQ(sum, 15);
}

void deques() safe {
  std2::deque<string> d{};
  mut d.push_back(string("b"));
  mut d.push_front(string("a"));
  mut d.push_back(string("c"));

  string joined{};
  for (const string^ e : d) mut joined.append(e.str());
  CHECK(joined.str() == "abc");

  for (string^ e : ^d) mut e.append("!");
  CHECK(d[0].str() == "a!");
  CHECK(d[2].str() == "c!");

  // The ring buffer wraps: a front push after back pushes.
  std2::deque<int> w{};
  for (int i = 0; i < 4; ++i) mut w.push_back(i);
  int dropped = (mut w.pop_front()).or_panic();
  mut w.push_back(4);
  mut w.push_front(dropped);
  int expect = 0;
  for (int^ e : ^w) { CHECK_EQ(*e, expect); ++expect; }
  CHECK_EQ(expect, 5);

  std2::vector<string> taken{};
  for (string e : rel d) mut taken.push_back(rel e);
  CHECK_EQ(taken.size(), 3u);
  CHECK(taken[1].str() == "b!");

  // Stopping early drops the elements not taken.
  std2::deque<string> e{};
  mut e.push_back(string("x"));
  mut e.push_back(string("y"));
  for (string s : rel e) {
    CHECK(s.str() == "x");
    break;
  }
}

void maps() safe {
  std2::map<string, int> m{};
  mut m.insert(string("b"), 2);
  mut m.insert(string("a"), 1);
  mut m.insert(string("c"), 3);

  string keys{};
  int sum = 0;
  for (const std2::map_entry<string, int>^ e : m) {
    mut keys.append(e->key.str());
    sum += e->value;
  }
  CHECK(keys.str() == "abc");
  CHECK_EQ(sum, 6);

  string taken{};
  for (std2::map_entry<string, int> e : rel m) mut taken.append(e.key.str());
  CHECK(taken.str() == "abc");

  std2::set<int> s{};
  mut s.insert(3);
  mut s.insert(1);
  mut s.insert(2);
  int expect = 1;
  for (const int^ k : s) { CHECK_EQ(*k, expect); ++expect; }
  expect = 1;
  for (int k : rel s) { CHECK_EQ(k, expect); ++expect; }
  CHECK_EQ(expect, 4);

  std2::set<string> early{};
  mut early.insert(string("p"));
  mut early.insert(string("q"));
  for (string k : rel early) {
    CHECK(k.str() == "p");
    break;
  }
}

void hashes() safe {
  std2::unordered_map<string, int> m{};
  for (int i = 0; i < 20; ++i) mut m.insert(std2::to_string(i), i);

  int sum = 0;
  for (const std2::map_entry<string, int>^ e : m) sum += e->value;
  CHECK_EQ(sum, 190);

  sum = 0;
  int count = 0;
  for (std2::map_entry<string, int> e : rel m) {
    sum += e.value;
    ++count;
  }
  CHECK_EQ(sum, 190);
  CHECK_EQ(count, 20);

  std2::unordered_set<string> s{};
  for (int i = 0; i < 20; ++i) mut s.insert(std2::to_string(i));
  count = 0;
  for (const string^ k : s) ++count;
  CHECK_EQ(count, 20);
  count = 0;
  for (string k : rel s) {
    CHECK(k.size() >= 1u);
    ++count;
  }
  CHECK_EQ(count, 20);

  std2::unordered_map<string, string> early{};
  mut early.insert(string("k1"), string("v1"));
  mut early.insert(string("k2"), string("v2"));
  for (std2::map_entry<string, string> e : rel early) break;
}

int main() safe {
  slices();
  deques();
  maps();
  hashes();
  return 0;
}
