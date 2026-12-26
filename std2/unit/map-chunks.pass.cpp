// std2::map and std2::set with enough keys to fill, split and join their
// chunks: whatever order the keys come and go in, lookups, iteration from
// either end, ranges and bounds agree with a flat_map that saw the same, and
// every key and value is dropped once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/ordered.h"

#feature on safety

using unit::counted;
using int_map = std2::map<int, int>;
using int_flat = std2::flat_map<int, int>;
using entry = std2::map_entry<int, int>;

void same(const int_map^ m, const int_flat^ f) safe {
  CHECK_EQ(m.size(), f.size());
  CHECK_EQ(m.empty(), f.empty());
  std::size_t i = 0;
  for (const entry^ e : m.iter()) {
    CHECK_EQ(e->key, f.entries()[i].key);
    CHECK_EQ(e->value, f.entries()[i].value);
    ++i;
  }
  CHECK_EQ(i, f.size());
  auto it = m.iter();
  while (i > 0) {
    --i;
    const entry^ e = (mut it.next_back()).or_panic();
    CHECK_EQ(e->key, f.entries()[i].key);
  }
  CHECK((mut it.next_back()).is_none());
  CHECK((mut it.next()).is_none());
}

// The i-th of n keys in an order: ascending, descending, or scrambled (n is
// prime to 7919).
int key_at(int order, int i, int n) safe {
  if (order == 0) return i;
  if (order == 1) return n - 1 - i;
  return (int)((long)i * 7919 % n);
}

void fill_and_empty() safe {
  const int n = 3000;
  for (int in = 0; in < 3; ++in) {
    for (int out = 0; out < 3; ++out) {
      int_map m{};
      int_flat f{};
      for (int i = 0; i < n; ++i) {
        int k = key_at(in, i, n);
        CHECK((mut m.insert(k, i)).is_none());
        mut f.insert(k, i);
        if (i % 500 == 0) same(m, f);
      }
      same(m, f);
      for (int i = 0; i < n; ++i) {
        int k = key_at(out, i, n);
        CHECK(m.contains_key(k));
        CHECK_EQ((mut m.remove(k)).or_panic(), (mut f.remove(k)).or_panic());
        CHECK(!m.contains_key(k));
        CHECK((mut m.remove(k)).is_none());
        if (i % 500 == 0) same(m, f);
      }
      CHECK(m.empty());
      CHECK(m.first().is_none());
      // An emptied map takes entries again.
      mut m.insert(1, 2);
      CHECK_EQ(m[1], 2);
    }
  }
}

// Keys are the even numbers, so the odd ones fall between two of them, at
// the edges of the chunks too.
void bounds_and_ranges() safe {
  const int n = 1000;
  int_map m{};
  for (int i = 0; i < n; ++i) mut m.insert(2 * key_at(2, i, n), i);
  for (int k = -1; k <= 2 * n; ++k) {
    auto lower = m.lower_bound(k);
    auto upper = m.upper_bound(k);
    int at_least = k < 0 ? 0 : k + k % 2;
    int above = k < 0 ? 0 : k + 2 - k % 2;
    if (at_least < 2 * n) CHECK_EQ((mut lower.next()).or_panic()->key, at_least);
    else CHECK((mut lower.next()).is_none());
    if (above < 2 * n) CHECK_EQ((mut upper.next()).or_panic()->key, above);
    else CHECK((mut upper.next()).is_none());
  }
  for (int low = 0; low < 2 * n; low += 61) {
    for (int high = 0; high <= 2 * n; high += 53) {
      int want = low < high ? (high + 1) / 2 - (low + 1) / 2 : 0;
      auto r = m.range(low, high);
      int count = 0;
      // From both ends in turn, until they meet.
      while (true) {
        std2::optional<const entry^> e = count % 2 == 0 ? mut r.next() : mut r.next_back();
        if (e.is_none()) break;
        int k = e.or_panic()->key;
        CHECK(k >= low);
        CHECK(k < high);
        ++count;
      }
      CHECK_EQ(count, want);
      CHECK((mut r.next()).is_none());
      CHECK((mut r.next_back()).is_none());
    }
  }
}

void from_both_ends() safe {
  const int n = 777;
  int_map m{};
  for (int i = 0; i < n; ++i) mut m.insert(i, -i);
  auto keys = m.keys();
  auto values = m.values();
  for (int i = 0; i < n / 2; ++i) {
    CHECK_EQ(*(mut keys.next()).or_panic(), i);
    CHECK_EQ(*(mut keys.next_back()).or_panic(), n - 1 - i);
    CHECK_EQ(*(mut values.next()).or_panic(), -i);
    CHECK_EQ(*(mut values.next_back()).or_panic(), -(n - 1 - i));
  }
  CHECK_EQ(*(mut keys.next_back()).or_panic(), n / 2);
  CHECK((mut keys.next()).is_none());
  CHECK((mut keys.next_back()).is_none());

  for (int front = 0; front <= n; front += 111) {
    auto it = (cpy m).into_iter();
    for (int i = 0; i < front; ++i) CHECK_EQ((mut it.next()).or_panic().key, i);
    for (int i = n - 1; i >= front; --i) CHECK_EQ((mut it.next_back()).or_panic().key, i);
    CHECK((mut it.next()).is_none());
    CHECK((mut it.next_back()).is_none());
  }
}

void pop_and_retain() safe {
  const int n = 1000;
  int_map m{};
  for (int i = 0; i < n; ++i) mut m.insert(key_at(2, i, 1000), i);
  for (int i = 0; i < 300; ++i) {
    CHECK_EQ((mut m.pop_first()).or_panic().key, i);
    CHECK_EQ((mut m.pop_last()).or_panic().key, n - 1 - i);
  }
  CHECK_EQ(m.size(), 400u);
  mut m.retain([](const int^ k, int^ v) safe -> bool { *v = *k + 1; return *k % 10 == 0; });
  CHECK_EQ(m.size(), 40u);
  int want = 300;
  for (const entry^ e : m.iter()) {
    CHECK_EQ(e->key, want);
    CHECK_EQ(e->value, want + 1);
    want += 10;
  }
  // The map is as good as new after its chunks were thinned out.
  for (int i = 0; i < n; ++i) mut m.insert(i, i);
  CHECK_EQ(m.size(), (std::size_t)n);
  mut m.for_each([](const int^ k, int^ v) safe { *v += *k; });
  for (int i = 0; i < n; ++i) CHECK_EQ(m[i], 2 * i);
  while ((mut m.pop_first()).is_some()) { }
  CHECK((mut m.pop_last()).is_none());
}

void get_or_insert() safe {
  int_map m{};
  // Around the split of a full chunk, the borrow is of the new value.
  for (int i = 0; i < 1000; ++i) {
    int k = key_at(2, i, 1000);
    int^ v = mut m.get_or_insert(k, k);
    CHECK_EQ(*v, k);
    *v = k + 1;
  }
  for (int i = 0; i < 1000; ++i) CHECK_EQ(*(mut m.get_or_insert(i, 0)), i + 1);
}

void drops() safe {
  int live = unit::live();
  {
    std2::map<counted, counted> m{};
    std2::set<counted> s{};
    for (int i = 0; i < 500; ++i) {
      mut m.insert(counted(key_at(2, i, 500)), counted(i));
      mut s.insert(counted(key_at(1, i, 500)));
    }
    CHECK_EQ(unit::live(), live + 1500);
    for (int i = 0; i < 100; ++i) mut m.pop_first();
    CHECK_EQ(unit::live(), live + 1300);
    mut m.retain([](const counted^ k, counted^ v) safe -> bool { return k->value % 2 == 0; });
    CHECK_EQ(unit::live(), live + 900);
    // What the iterator still holds goes with it.
    auto it = (rel m).into_iter();
    for (int i = 0; i < 50; ++i) {
      mut it.next();
      mut it.next_back();
    }
    CHECK_EQ(unit::live(), live + 700);
    drp it;
    CHECK_EQ(unit::live(), live + 500);
    std2::set<counted> copy = cpy s;
    CHECK(copy == s);
    CHECK_EQ(unit::live(), live + 1000);
    mut s.clear();
    CHECK_EQ(unit::live(), live + 500);
  }
  CHECK_EQ(unit::live(), live);
}

void sets() safe {
  std2::set<int> s{};
  for (int i = 0; i < 1000; ++i) CHECK(mut s.insert(key_at(2, i, 1000)));
  CHECK_EQ(unit::left(s.range(100, 400)), 300u);
  CHECK_EQ(unit::left(s.lower_bound(990)), 10u);
  CHECK_EQ(unit::left(s.upper_bound(990)), 9u);
  CHECK_EQ(*s.first().or_panic(), 0);
  CHECK_EQ(*s.last().or_panic(), 999);
  CHECK_EQ((mut s.pop_first()).or_panic(), 0);
  CHECK_EQ((mut s.pop_last()).or_panic(), 999);
  auto it = (rel s).into_iter();
  CHECK_EQ((mut it.next()).or_panic(), 1);
  CHECK_EQ((mut it.next_back()).or_panic(), 998);
  int sum = 0;
  for (int k : rel it) sum += k;
  CHECK_EQ(sum, 999 * 500 - 999 - 999);
}

void split_off() safe {
  int live = unit::live();
  {
    std2::vector<counted> v{};
    for (int i = 0; i < 10; ++i) mut v.push_back(counted(i));
    std2::vector<counted> tail = mut v.split_off(4);
    CHECK_EQ(v.size(), 4u);
    CHECK_EQ(tail.size(), 6u);
    CHECK_EQ(tail[0].value, 4);
    CHECK_EQ(tail[5].value, 9);
    CHECK((mut v.split_off(4)).empty());
    std2::vector<counted> all = mut v.split_off(0);
    CHECK(v.empty());
    CHECK_EQ(all.size(), 4u);
    mut v.push_back(counted(1));
    CHECK_EQ(unit::live(), live + 11);
  }
  CHECK_EQ(unit::live(), live);
}

// Fast whatever the order: 200,000 keys that each go to the front.
void many() safe {
  int_map m{};
  for (int i = 200000; i > 0; --i) mut m.insert(i, i);
  CHECK_EQ(m.size(), 200000u);
  CHECK_EQ(m.first().or_panic()->key, 1);
  for (int i = 1; i <= 200000; ++i) mut m.remove(i);
  CHECK(m.empty());
}

int main() safe {
  fill_and_empty();
  bounds_and_ranges();
  from_both_ends();
  pop_and_retain();
  get_or_insert();
  drops();
  sets();
  split_off();
  many();
  return 0;
}
