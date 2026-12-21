// Iterating a std2::vector: iter() through a shared and a mutable borrow,
// slice_iterator stepped with next(), ranged-for over a borrow, a mutable
// borrow and the vector itself (which consumes it through into_iterator),
// and an into_iterator dropped before it is finished.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

int sum_iter(const std2::vector<int>^ v) safe {
  int total = 0;
  auto it = v.iter();
  for (;;) {
    auto item = mut it.next();
    if (item.is_none()) break;
    total += *(rel item).or_panic();
  }
  return total;
}

void iter_shared() safe {
  std2::vector<int> v { 1, 2, 3 };
  CHECK_EQ(sum_iter(v), 6);
  std2::vector<int> empty { };
  CHECK_EQ(sum_iter(empty), 0);
  // Past the end it keeps giving none.
  auto it = empty.iter();
  CHECK(mut it.next().is_none());
  CHECK(mut it.next().is_none());
}

void iter_mutable() safe {
  std2::vector<int> v { 1, 2, 3 };
  {
    auto it = mut v.iter();
    for (;;) {
      auto item = mut it.next();
      if (item.is_none()) break;
      int^ x = (rel item).or_panic();
      *x *= 10;
    }
  }
  CHECK_EQ(v[0], 10);
  CHECK_EQ(v[1], 20);
  CHECK_EQ(v[2], 30);
}

void slice_iterator() safe {
  std2::vector<int> v { 4, 5 };
  std2::slice_iterator<const int> it(v.slice());
  CHECK_EQ(*mut it.next().or_panic(), 4);
  // A copy of the iterator continues from the same place, independently.
  std2::slice_iterator<const int> copy = it;
  CHECK_EQ(*mut it.next().or_panic(), 5);
  CHECK(mut it.next().is_none());
  CHECK_EQ(*mut copy.next().or_panic(), 5);
  CHECK(mut copy.next().is_none());
  std2::slice_iterator<int> writer(mut v.slice());
  *mut writer.next().or_panic() = 40;
  CHECK_EQ(v[0], 40);
}

void for_shared() safe {
  std2::vector<std2::string> names { };
  mut names.push_back(std2::string("a"));
  mut names.push_back(std2::string("bc"));
  std::size_t total = 0;
  for (const std2::string^ name : names) total += name.size();
  CHECK_EQ(total, 3u);
  // The vector is intact afterwards.
  CHECK_EQ(names.size(), 2u);
  int count = 0;
  for (const std2::string^ name : names.iter()) ++count;
  CHECK_EQ(count, 2);
}

void for_mutable() safe {
  std2::vector<int> v { 1, 2, 3 };
  for (int^ x : ^v) *x += 1;
  CHECK_EQ(v[0], 2);
  CHECK_EQ(v[2], 4);
  std2::vector<int> empty { };
  for (int^ x : ^empty) *x = 0;
  CHECK(empty.empty());
}

// Iterating the vector itself takes its elements, one at a time.
void for_consuming() safe {
  {
    std2::vector<unit::counted> v { };
    for (int i = 0; i < 4; ++i) mut v.push_back(unit::counted(i));
    int before = unit::copies();
    int total = 0;
    for (unit::counted c : rel v) {
      total += c.value;
      // The ones not yet reached are still alive, the earlier ones gone.
      CHECK_EQ(unit::live(), 4 - c.value);
    }
    CHECK_EQ(total, 6);
    CHECK_EQ(unit::live(), 0);
    CHECK_EQ(unit::copies(), before);
  }
  {
    std2::vector<unit::counted> empty { };
    for (unit::counted c : rel empty) CHECK(false);
  }
  CHECK_EQ(unit::live(), 0);
}

// Leaving the loop early drops the elements that were not reached, and the
// buffer.
void for_consuming_left_early() safe {
  std2::vector<unit::counted> v { };
  for (int i = 0; i < 5; ++i) mut v.push_back(unit::counted(i));
  for (unit::counted c : rel v) {
    if (c.value == 1) break;
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  iter_shared();
  iter_mutable();
  slice_iterator();
  for_shared();
  for_mutable();
  for_consuming();
  for_consuming_left_early();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
