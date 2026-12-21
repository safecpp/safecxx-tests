// Slices: slice_from_raw_parts, subslice of a shared and of a mutable slice,
// slices of built-in arrays, and slice_iterator over a slice.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

int sum(const [int; dyn]^ s) safe {
  int total = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i) total += s[i];
  return total;
}

void from_raw_parts() safe {
  int values[4] { 1, 2, 3, 4 };
  unsafe {
    const int* p = &values[0];
    const [int; dyn]^ shared = std2::slice_from_raw_parts(p, 4);
  }
  CHECK_EQ((*shared)~length, 4u);
  CHECK_EQ(sum(shared), 10);
  unsafe {
    int* q = &values[0];
    [int; dyn]^ writable = std2::slice_from_raw_parts(q, 2);
  }
  writable[1] = 20;
  CHECK_EQ(values[1], 20);
  // No elements: any pointer will do, including null.
  unsafe { const [int; dyn]^ none = std2::slice_from_raw_parts(static_cast<const int*>(nullptr), 0); }
  CHECK_EQ((*none)~length, 0u);
  CHECK_EQ(sum(none), 0);
}

void subslice_shared() safe {
  std2::vector<int> v { 0, 1, 2, 3, 4 };
  const [int; dyn]^ all = v.slice();
  CHECK_EQ(sum(std2::subslice(all, 0, 5)), 10);      // the whole slice
  CHECK_EQ(sum(std2::subslice(all, 1, 3)), 3);       // the middle
  CHECK_EQ(sum(std2::subslice(all, 4, 5)), 4);       // the last element
  CHECK_EQ((*std2::subslice(all, 0, 0))~length, 0u); // empty at the start
  CHECK_EQ((*std2::subslice(all, 5, 5))~length, 0u); // empty at the end
  CHECK_EQ((*std2::subslice(all, 2, 2))~length, 0u);
  // A subslice of a subslice counts from the inner one's start.
  const [int; dyn]^ inner = std2::subslice(std2::subslice(all, 1, 4), 1, 2);
  CHECK_EQ((*inner)~length, 1u);
  CHECK_EQ(inner[0], 2);
}

void subslice_mutable() safe {
  std2::vector<int> v { 0, 1, 2, 3, 4 };
  [int; dyn]^ tail = std2::subslice(mut v.slice(), 3, 5);
  tail[0] = 30;
  tail[1] = 40;
  CHECK_EQ(v[3], 30);
  CHECK_EQ(v[4], 40);
  CHECK_EQ(v[2], 2);
  std2::vector<std2::string> names { };
  mut names.push_back(std2::string("a"));
  mut names.push_back(std2::string("b"));
  [std2::string; dyn]^ last = std2::subslice(mut names.slice(), 1, 2);
  mut last[0] += "!";
  CHECK(names[1] == std2::string_view("b!"));
}

void arrays() safe {
  [int; 4] a { 1, 2, 3, 4 };
  CHECK_EQ(a~length, 4u);
  const [int; dyn]^ s = ^const a;
  CHECK_EQ(sum(s), 10);
  CHECK_EQ(sum(std2::subslice(s, 1, 3)), 5);
  [int; dyn]^ w = ^a;
  w[0] = 10;
  CHECK_EQ(a[0], 10);
}

void iterate() safe {
  [int; 3] a { 1, 2, 3 };
  std2::slice_iterator<const int> it(^const a);
  int total = 0;
  for (;;) {
    auto item = mut it.next();
    if (item.is_none()) break;
    total += *(rel item).or_panic();
  }
  CHECK_EQ(total, 6);
  // Over a mutable slice the items are mutable borrows.
  for (int^ x : std2::slice_iterator<int>(^a)) *x *= 2;
  CHECK_EQ(a[0], 2);
  CHECK_EQ(a[2], 6);
  // A slice_iterator is itself a range. Looping over a borrow of one, shared
  // or mutable, works on a copy of it and leaves it where it was; looping
  // over it by value uses it up.
  std2::slice_iterator<const int> range(^const a);
  int through_shared = 0;
  for (const int^ x : range) through_shared += *x;
  CHECK_EQ(through_shared, 12);
  int through_mutable = 0;
  for (const int^ x : ^range) through_mutable += *x;
  CHECK_EQ(through_mutable, 12);
  CHECK_EQ(*mut range.next().or_panic(), 2);
  // An empty slice gives nothing.
  std2::vector<int> empty { };
  for (const int^ x : std2::slice_iterator<const int>(empty.slice())) CHECK(false);
}

int main() safe {
  from_raw_parts();
  subslice_shared();
  subslice_mutable();
  arrays();
  iterate();
  return 0;
}
