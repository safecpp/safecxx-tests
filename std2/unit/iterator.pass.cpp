// std2::iterator and std2::make_iter: a ranged-for over a user type calls
// the iter overload that matches how the range is written, then next until
// it gives none; and the same loop over the std2 types that implement the
// interfaces.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

// Counts from 0 up to end; `how` records which iter overload made it.
struct counter {
  int how;
  int cur;
  int end;
};

impl counter : std2::iterator {
  using item_type = int;
  std2::optional<int> next(self^) safe override {
    if (self->cur == self->end) return .none;
    return .some(self->how * 100 + self->cur++);
  }
};

struct range {
  int n;
};

impl range : std2::make_iter {
  using iter_type = counter;
  using iter_mut_type = counter;
  using into_iter_type = counter;
  iter_type iter(const self^) safe override { return counter{1, 0, self->n}; }
  iter_mut_type iter(self^) safe override { return counter{2, 0, self->n}; }
  into_iter_type iter(self) safe override { return counter{3, 0, self.n}; }
};

void next_until_none() safe {
  counter c{0, 0, 2};
  CHECK_EQ(mut c.std2::iterator::next().or_panic(), 0);
  CHECK_EQ(mut c.std2::iterator::next().or_panic(), 1);
  CHECK(mut c.std2::iterator::next().is_none());
  // It keeps giving none.
  CHECK(mut c.std2::iterator::next().is_none());
}

void which_iter() safe {
  range r{3};
  int shared = 0;
  for (int x : r) shared += x;
  CHECK_EQ(shared, 100 + 101 + 102);
  int mutable_ = 0;
  for (int x : ^r) mutable_ += x;
  CHECK_EQ(mutable_, 200 + 201 + 202);
  int consumed = 0;
  for (int x : range{3}) consumed += x;
  CHECK_EQ(consumed, 300 + 301 + 302);
  const range cr{2};
  int constant = 0;
  for (int x : cr) constant += x;
  CHECK_EQ(constant, 100 + 101);
}

void empty_range() safe {
  int runs = 0;
  for (int x : range{0}) ++runs;
  CHECK_EQ(runs, 0);
}

void break_and_continue() safe {
  int sum = 0;
  for (int x : range{10}) {
    int v = x - 300;
    if (v % 2 == 1) continue;
    if (v == 6) break;
    sum += v;
  }
  CHECK_EQ(sum, 0 + 2 + 4);
}

// A vector implements make_iter: shared borrows of the elements, mutable
// borrows, or the elements themselves.
void over_vector() safe {
  std2::vector<int> v{};
  mut v.push_back(1);
  mut v.push_back(2);
  mut v.push_back(3);
  int sum = 0;
  for (const int^ x : v) sum += *x;
  CHECK_EQ(sum, 6);
  for (int^ x : ^v) *x *= 10;
  CHECK_EQ(v[0] + v[1] + v[2], 60);
  int total = 0;
  for (int x : rel v) total += x;
  CHECK_EQ(total, 60);
}

// Consuming a vector hands each element to the loop; elements the loop
// never reaches are dropped with the iterator.
void consuming_drops() safe {
  {
    std2::vector<counted> v{};
    for (int i = 0; i < 5; ++i) mut v.push_back(counted(i));
    CHECK_EQ(unit::live(), 5);
    int seen = 0;
    for (counted c : rel v) {
      if (c.value == 2) break;
      ++seen;
    }
    CHECK_EQ(seen, 2);
    CHECK_EQ(unit::live(), 0);
  }
  CHECK_EQ(unit::live(), 0);
}

// The iterators that std2 containers return are their own make_iter.
void over_slice_iterators() safe {
  std2::set<int> s{};
  mut s.insert(3);
  mut s.insert(1);
  mut s.insert(2);
  int order = 0;
  for (const int^ k : s.iter()) order = order * 10 + *k;
  CHECK_EQ(order, 123);
  std2::map<int, int> m{};
  mut m.insert(2, 20);
  mut m.insert(1, 10);
  int keys = 0;
  int values = 0;
  for (const std2::map_entry<int, int>^ e : m.iter()) {
    keys = keys * 10 + e->key;
    values += e->value;
  }
  CHECK_EQ(keys, 12);
  CHECK_EQ(values, 30);
}

int main() safe {
  next_until_none();
  which_iter();
  empty_range();
  break_and_continue();
  over_vector();
  consuming_drops();
  over_slice_iterators();
  return 0;
}
