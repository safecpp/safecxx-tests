// std2 algorithms that rearrange a slice: sort and stable_sort (by `<` and
// by a comparison), reverse, rotate and partition. Each keeps every element
// exactly once, including with a comparison that contradicts itself.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

bool is(const std2::vector<int>^ v, std2::vector<int> want) safe {
  return *v == want;
}

bool ascending(const std2::vector<int>^ v) safe {
  for (std::size_t i = 1; i < v.size(); ++i)
    if (v[i] < v[i - 1]) return false;
  return true;
}

// A fixed pseudo-random sequence of n values below bound.
std2::vector<int> scrambled(std::size_t n, unsigned bound) safe {
  std2::vector<int> v { };
  unsigned state = 12345;
  for (std::size_t i = 0; i < n; ++i) {
    state = state * 1103515245u + 12345u;
    mut v.push_back((int)((state >> 16) % bound));
  }
  return rel v;
}

long total(const std2::vector<int>^ v) safe {
  long sum = 0;
  for (std::size_t i = 0; i < v.size(); ++i) sum += v[i];
  return sum;
}

void sort_sizes() safe {
  // Every length from empty up, so each shape of heap is built.
  for (std::size_t n = 0; n < 40; ++n) {
    std2::vector<int> v = scrambled(n, 20);
    long before = total(v);
    std2::sort(mut v.slice());
    CHECK(ascending(v));
    CHECK_EQ(v.size(), n);
    CHECK_EQ(total(v), before);
  }
  std2::vector<int> big = scrambled(5000, 1000);
  std2::sort(mut big.slice());
  CHECK(ascending(big));
}

void sort_shapes() safe {
  std2::vector<int> sorted { 1, 2, 3, 4, 5 };
  std2::sort(mut sorted.slice());
  CHECK(is(sorted, std2::vector<int> { 1, 2, 3, 4, 5 }));
  std2::vector<int> reversed { 5, 4, 3, 2, 1 };
  std2::sort(mut reversed.slice());
  CHECK(is(reversed, std2::vector<int> { 1, 2, 3, 4, 5 }));
  std2::vector<int> equal { 7, 7, 7, 7 };
  std2::sort(mut equal.slice());
  CHECK(is(equal, std2::vector<int> { 7, 7, 7, 7 }));
  std2::vector<int> two { 2, 1 };
  std2::sort(mut two.slice());
  CHECK(is(two, std2::vector<int> { 1, 2 }));
  // Part of a vector: the rest is untouched.
  std2::vector<int> part { 9, 3, 2, 1, 0 };
  std2::sort(std2::subslice(mut part.slice(), 1, 4));
  CHECK(is(part, std2::vector<int> { 9, 1, 2, 3, 0 }));
}

void sort_with_comparison() safe {
  std2::vector<int> v { 3, 1, 4, 1, 5 };
  std2::sort(mut v.slice(), [](const int^ a, const int^ b) safe { return *b < *a; });
  CHECK(is(v, std2::vector<int> { 5, 4, 3, 1, 1 }));
  // A comparison that captures.
  int pivot = 3;
  std2::sort(mut v.slice(), [pivot](const int^ a, const int^ b) safe {
    int da = *a < pivot ? pivot - *a : *a - pivot;
    int db = *b < pivot ? pivot - *b : *b - pivot;
    return da < db;
  });
  CHECK_EQ(v[0], 3);
  // A named ordering type.
  std2::sort(mut v.slice(), std2::less<int> { });
  CHECK(is(v, std2::vector<int> { 1, 1, 3, 4, 5 }));
}

void sort_owning_elements() safe {
  std2::vector<std2::string> words { };
  mut words.push_back(std2::string("pear"));
  mut words.push_back(std2::string("apple"));
  mut words.push_back(std2::string("fig"));
  mut words.push_back(std2::string("apple"));
  std2::sort(mut words.slice());
  CHECK(words[0] == std2::string_view("apple"));
  CHECK(words[1] == std2::string_view("apple"));
  CHECK(words[2] == std2::string_view("fig"));
  CHECK(words[3] == std2::string_view("pear"));
  {
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 50; ++i) mut c.push_back(unit::counted((i * 37) % 50));
    int before = unit::copies();
    std2::sort(mut c.slice());
    for (int i = 0; i < 50; ++i) CHECK_EQ(c[(std::size_t)i].value, i);
    CHECK_EQ(unit::copies(), before);
    CHECK_EQ(unit::live(), 50);
  }
  CHECK_EQ(unit::live(), 0);
}

// A comparison that is not an ordering gives some arrangement of the same
// elements; it reads and writes nothing outside the slice (the sanitizer
// would say) and loses or repeats nothing.
void sort_with_inconsistent_comparison() safe {
  {
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 64; ++i) mut c.push_back(unit::counted(i));
    std2::sort(mut c.slice(), [](const unit::counted^ a, const unit::counted^ b) safe { return true; });
    CHECK_EQ(c.size(), 64u);
    std2::sort(mut c.slice(), [](const unit::counted^ a, const unit::counted^ b) safe {
      return (a->value * 7 + b->value * 3) % 5 < 2;
    });
    std2::stable_sort(mut c.slice(), [](const unit::counted^ a, const unit::counted^ b) safe { return true; });
    std2::stable_sort(mut c.slice(), [](const unit::counted^ a, const unit::counted^ b) safe {
      return (a->value * 7 + b->value * 3) % 5 < 2;
    });
    CHECK_EQ(unit::live(), 64);
    // Sorted properly afterwards, every value is there once.
    std2::sort(mut c.slice());
    for (int i = 0; i < 64; ++i) CHECK_EQ(c[(std::size_t)i].value, i);
  }
  CHECK_EQ(unit::live(), 0);
}

struct keyed {
  int key;
  int tag;
  bool operator<(self const^, keyed const^ rhs) safe { return self->key < rhs->key; }
};

void stable_sort() safe {
  for (std::size_t n = 0; n < 40; ++n) {
    std2::vector<int> v = scrambled(n, 20);
    long before = total(v);
    std2::stable_sort(mut v.slice());
    CHECK(ascending(v));
    CHECK_EQ(total(v), before);
  }
  // Equal keys keep the order they came in.
  std2::vector<keyed> v { };
  for (int i = 0; i < 200; ++i) mut v.push_back(keyed{(i * 7) % 5, i});
  std2::stable_sort(mut v.slice());
  for (std::size_t i = 1; i < v.size(); ++i) {
    CHECK(!(v[i].key < v[i - 1].key));
    if (v[i].key == v[i - 1].key) CHECK(v[i - 1].tag < v[i].tag);
  }
}

void stable_sort_with_comparison() safe {
  std2::vector<keyed> v { };
  for (int i = 0; i < 100; ++i) mut v.push_back(keyed{i % 4, i});
  // Descending by key; equal keys still in arrival order.
  std2::stable_sort(mut v.slice(), [](const keyed^ a, const keyed^ b) safe { return b->key < a->key; });
  CHECK_EQ(v[0].key, 3);
  CHECK_EQ(v[99].key, 0);
  for (std::size_t i = 1; i < v.size(); ++i)
    if (v[i].key == v[i - 1].key) CHECK(v[i - 1].tag < v[i].tag);
  {
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 30; ++i) mut c.push_back(unit::counted(29 - i));
    int before = unit::copies();
    std2::stable_sort(mut c.slice());
    for (int i = 0; i < 30; ++i) CHECK_EQ(c[(std::size_t)i].value, i);
    CHECK_EQ(unit::copies(), before);
    std2::vector<std2::string> words { };
    mut words.push_back(std2::string("b"));
    mut words.push_back(std2::string("a"));
    std2::stable_sort(mut words.slice());
    CHECK(words[0] == std2::string_view("a"));
  }
  CHECK_EQ(unit::live(), 0);
}

void reverse() safe {
  std2::vector<int> empty { };
  std2::reverse(mut empty.slice());
  std2::vector<int> one { 1 };
  std2::reverse(mut one.slice());
  CHECK(is(one, std2::vector<int> { 1 }));
  std2::vector<int> even { 1, 2, 3, 4 };
  std2::reverse(mut even.slice());
  CHECK(is(even, std2::vector<int> { 4, 3, 2, 1 }));
  std2::vector<int> odd { 1, 2, 3 };
  std2::reverse(mut odd.slice());
  CHECK(is(odd, std2::vector<int> { 3, 2, 1 }));
  std2::reverse(mut odd.slice());
  CHECK(is(odd, std2::vector<int> { 1, 2, 3 }));
  std2::vector<std2::string> words { };
  mut words.push_back(std2::string("a"));
  mut words.push_back(std2::string("b"));
  std2::reverse(mut words.slice());
  CHECK(words[0] == std2::string_view("b"));
}

void rotate() safe {
  std2::vector<int> v { 0, 1, 2, 3, 4 };
  std2::rotate(mut v.slice(), 2);
  CHECK(is(v, std2::vector<int> { 2, 3, 4, 0, 1 }));
  std2::rotate(mut v.slice(), 0);                 // nothing moves
  CHECK(is(v, std2::vector<int> { 2, 3, 4, 0, 1 }));
  std2::rotate(mut v.slice(), 5);                 // a full turn
  CHECK(is(v, std2::vector<int> { 2, 3, 4, 0, 1 }));
  std2::rotate(mut v.slice(), 1);
  CHECK(is(v, std2::vector<int> { 3, 4, 0, 1, 2 }));
  std2::rotate(mut v.slice(), 4);
  CHECK(is(v, std2::vector<int> { 2, 3, 4, 0, 1 }));
  std2::vector<int> empty { };
  std2::rotate(mut empty.slice(), 0);
  std2::vector<int> one { 1 };
  std2::rotate(mut one.slice(), 1);
  CHECK(is(one, std2::vector<int> { 1 }));
  {
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 7; ++i) mut c.push_back(unit::counted(i));
    std2::rotate(mut c.slice(), 3);
    CHECK_EQ(c[0].value, 3);
    CHECK_EQ(c[6].value, 2);
    CHECK_EQ(unit::live(), 7);
  }
  CHECK_EQ(unit::live(), 0);
}

void partition() safe {
  std2::vector<int> v { 1, 2, 3, 4, 5, 6, 7 };
  std::size_t evens = std2::partition(mut v.slice(), [](const int^ x) safe { return *x % 2 == 0; });
  CHECK_EQ(evens, 3u);
  for (std::size_t i = 0; i < v.size(); ++i) CHECK_EQ(v[i] % 2 == 0, i < evens);
  CHECK_EQ(total(v), 28);
  CHECK_EQ(std2::partition(mut v.slice(), [](const int^ x) safe { return true; }), 7u);
  CHECK_EQ(std2::partition(mut v.slice(), [](const int^ x) safe { return false; }), 0u);
  CHECK_EQ(total(v), 28);
  std2::vector<int> empty { };
  CHECK_EQ(std2::partition(mut empty.slice(), [](const int^ x) safe { return true; }), 0u);
  {
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 9; ++i) mut c.push_back(unit::counted(i));
    int limit = 4;
    std::size_t small = std2::partition(mut c.slice(), [limit](const unit::counted^ x) safe { return x->value < limit; });
    CHECK_EQ(small, 4u);
    CHECK_EQ(unit::live(), 9);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  sort_sizes();
  sort_shapes();
  sort_with_comparison();
  sort_owning_elements();
  sort_with_inconsistent_comparison();
  stable_sort();
  stable_sort_with_comparison();
  reverse();
  rotate();
  partition();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
