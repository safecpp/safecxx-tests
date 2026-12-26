// Pieces of a slice: split_at, get, first, last, chunks, windows, to_array,
// each on shared and mutable slices, empty ones and at the edges; equality
// (equal_elements, starts_with, ends_with and the slice type's impls); and
// two threads writing the halves of one buffer.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using ints = const [int; dyn]^;

int sum(ints s) safe {
  int total = 0;
  for (const int^ x : s) total += *x;
  return total;
}

void split() safe {
  std2::vector<int> v { 1, 2, 3, 4, 5 };
  {
    auto [low, high] = std2::split_at(v.slice(), 2);
    CHECK_EQ((*low)~length, 2u);
    CHECK_EQ((*high)~length, 3u);
    CHECK_EQ(sum(low), 3);
    CHECK_EQ(sum(high), 12);
  }
  CHECK_EQ((*std2::split_at(v.slice(), 0).first)~length, 0u);
  CHECK_EQ((*std2::split_at(v.slice(), 0).second)~length, 5u);
  CHECK_EQ((*std2::split_at(v.slice(), 5).first)~length, 5u);
  CHECK_EQ((*std2::split_at(v.slice(), 5).second)~length, 0u);

  // Both halves are written while both are alive.
  {
    auto [low, high] = std2::split_at(mut v.slice(), 2);
    low[0] = 10;
    high[0] = 30;
    low[1] = high[2];
  }
  CHECK_EQ(v[0], 10);
  CHECK_EQ(v[1], 5);
  CHECK_EQ(v[2], 30);
}

void elements() safe {
  std2::vector<int> v { 1, 2, 3 };
  CHECK_EQ(*std2::get(v.slice(), 1).or_panic(), 2);
  CHECK_EQ(*std2::get(v.slice(), 2).or_panic(), 3);
  CHECK(std2::get(v.slice(), 3).is_none());
  CHECK(std2::get(v.slice(), std::size_t(-1)).is_none());
  CHECK_EQ(*std2::first(v.slice()).or_panic(), 1);
  CHECK_EQ(*std2::last(v.slice()).or_panic(), 3);
  *std2::first(mut v.slice()).or_panic() = 10;
  *std2::last(mut v.slice()).or_panic() = 30;
  *std2::get(mut v.slice(), 1).or_panic() = 20;
  CHECK_EQ(sum(v.slice()), 60);
  std2::vector<int> empty { };
  CHECK(std2::first(empty.slice()).is_none());
  CHECK(std2::last(empty.slice()).is_none());
  CHECK(std2::get(empty.slice(), 0).is_none());
}

void chunks() safe {
  std2::vector<int> v { 1, 2, 3, 4, 5 };
  {
    auto it = std2::chunks(v.slice(), 2);
    CHECK_EQ(sum((mut it.next()).or_panic()), 3);
    CHECK_EQ(sum((mut it.next()).or_panic()), 7);
    ints rest = (mut it.next()).or_panic();
    CHECK_EQ((*rest)~length, 1u);
    CHECK_EQ(sum(rest), 5);
    CHECK((mut it.next()).is_none());
    CHECK((mut it.next()).is_none());
  }
  // From the back the short chunk comes first; the two ends meet.
  {
    auto it = std2::chunks(v.slice(), 2);
    CHECK_EQ(sum((mut it.next_back()).or_panic()), 5);
    CHECK_EQ(sum((mut it.next()).or_panic()), 3);
    CHECK_EQ(sum((mut it.next_back()).or_panic()), 7);
    CHECK((mut it.next_back()).is_none());
    CHECK((mut it.next()).is_none());
  }
  CHECK_EQ(std2::count(std2::chunks(v.slice(), 5)), 1u);
  CHECK_EQ(std2::count(std2::chunks(v.slice(), std::size_t(-1))), 1u);
  CHECK_EQ(std2::count(std2::chunks(v.slice(), 1)), 5u);
  std2::vector<int> empty { };
  CHECK_EQ(std2::count(std2::chunks(empty.slice(), 3)), 0u);

  // Mutable chunks are held at the same time.
  {
    auto it = std2::chunks(mut v.slice(), 2);
    [int; dyn]^ a = (mut it.next()).or_panic();
    [int; dyn]^ b = (mut it.next()).or_panic();
    a[0] = b[1];
    b[1] = 9;
  }
  CHECK_EQ(v[0], 4);
  CHECK_EQ(v[3], 9);

  for ([int; dyn]^ c : std2::chunks(mut v.slice(), 2)) c[0] = 0;
  CHECK_EQ(sum(v.slice()), 2 + 9);

  // Iterating a mutable chunks iterator through a borrow takes its rest.
  {
    auto it = std2::chunks(mut v.slice(), 2);
    int n = 0;
    for ([int; dyn]^ c : ^it) n += (int)(*c)~length;
    CHECK_EQ(n, 5);
    CHECK((mut it.next()).is_none());
  }
}

void windows() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  int seen = 0;
  for (ints w : std2::windows(v.slice(), 2)) seen = seen * 100 + w[0] * 10 + w[1];
  CHECK_EQ(seen, 122334);
  CHECK_EQ(std2::count(std2::windows(v.slice(), 4)), 1u);
  CHECK_EQ(std2::count(std2::windows(v.slice(), 5)), 0u);
  CHECK_EQ(std2::count(std2::windows(v.slice(), 1)), 4u);
  auto it = std2::windows(v.slice(), 3);
  CHECK_EQ(sum((mut it.next_back()).or_panic()), 9);
  CHECK_EQ(sum((mut it.next_back()).or_panic()), 6);
  CHECK((mut it.next_back()).is_none());
}

void equality() safe {
  std2::vector<int> v { 1, 2, 3 };
  std2::vector<int> same { 1, 2, 3 };
  std2::vector<int> other { 1, 2, 4 };
  std2::vector<int> empty { };
  ints a = v.slice();
  CHECK(std2::equal_elements(a, same.slice()));
  CHECK(!std2::equal_elements(a, other.slice()));
  CHECK(!std2::equal_elements(a, std2::subslice(a, 0, 2)));
  CHECK(std2::equal_elements(empty.slice(), empty.slice()));

  CHECK(std2::starts_with(a, std2::subslice(a, 0, 2)));
  CHECK(std2::starts_with(a, a));
  CHECK(std2::starts_with(a, empty.slice()));
  CHECK(!std2::starts_with(a, std2::subslice(a, 1, 3)));
  CHECK(!std2::starts_with(std2::subslice(a, 0, 2), a));
  CHECK(std2::ends_with(a, std2::subslice(a, 1, 3)));
  CHECK(std2::ends_with(a, empty.slice()));
  CHECK(!std2::ends_with(a, std2::subslice(a, 0, 2)));
  CHECK(!std2::ends_with(std2::subslice(a, 1, 3), a));

  // The slice type's impls agree with those of the vector.
  using slice = [int; dyn];
  using vec = std2::vector<int>;
  CHECK(impl<slice, std2::equal>::eq(a, same.slice()));
  CHECK(!impl<slice, std2::equal>::eq(a, other.slice()));
  CHECK(impl<slice, std2::ordered>::cmp(a, other.slice()) == std2::ordering::less);
  CHECK(impl<slice, std2::ordered>::cmp(a, std2::subslice(a, 0, 2)) == std2::ordering::greater);
  CHECK(impl<slice, std2::hashable>::hash(a) == impl<vec, std2::hashable>::hash(^const v));
}

void arrays() safe {
  std2::vector<int> v { 1, 2, 3 };
  [int; 2] a = std2::to_array<2>(std2::subslice(v.slice(), 1, 3)).or_panic();
  CHECK_EQ(a[0], 2);
  CHECK_EQ(a[1], 3);
  CHECK(std2::to_array<2>(v.slice()).is_none());
  CHECK(std2::to_array<4>(v.slice()).is_none());
  {
    std2::vector<counted> c { };
    mut c.push_back(counted(1));
    mut c.push_back(counted(2));
    int before = unit::copies();
    CHECK(std2::to_array<3>(c.slice()).is_none());
    CHECK_EQ(unit::copies(), before);
    [counted; 2] copy = std2::to_array<2>(c.slice()).or_panic();
    CHECK_EQ(copy[1].value, 2);
    CHECK_EQ(unit::live(), 4);
  }
  CHECK_EQ(unit::live(), 0);
}

void add([int; dyn]^ s, int n) safe {
  for (int^ x : s) *x += n;
}

void threads() safe {
  std2::vector<int> v { };
  for (int i = 0; i < 1000; ++i) mut v.push_back(0);
  {
    auto [low, high] = std2::split_at(mut v.slice(), 400);
    std2::thread::scope([low]() mutable safe { add(low, 1); }, [high]() mutable safe { add(high, 2); });
  }
  CHECK_EQ(sum(v.slice()), 400 + 1200);
}

int main() safe {
  split();
  elements();
  chunks();
  windows();
  equality();
  arrays();
  threads();
  return 0;
}
