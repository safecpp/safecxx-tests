// The view adaptors and the functions that consume an iterator, over
// number ranges and slices, so that every check runs in a constant
// expression as well as in the program. The other view tests collect into a
// vector, which a constant expression can't make; chunk and slide give
// vectors themselves and are not here.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O1 %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

namespace views = std2::views;

// The items of an iterator of digits as one number.
template<class I>
constexpr int digits(I it) safe {
  int n = 0;
  for (int x : rel it) n = n * 10 + x;
  return n;
}

constexpr bool even(const int^ x) safe { return *x % 2 == 0; }
constexpr bool small(const int^ x) safe { return *x < 3; }
constexpr int twice(int x) safe { return x * 2; }

constexpr void sources() safe {
  CHECK_EQ(digits(views::iota(1, 5)), 1234);
  CHECK_EQ(digits(views::iota(5, 5)), 0);
  CHECK_EQ(digits(views::take(views::iota(7), 2)), 78);
  CHECK_EQ(digits(views::repeat(4, 3)), 444);
  CHECK_EQ(digits(views::take(views::repeat(1), 2)), 11);
  CHECK_EQ(digits(views::single(9)), 9);
  CHECK_EQ(digits(views::empty<int>()), 0);
}

constexpr void adaptors() safe {
  CHECK_EQ(digits(views::transform(views::iota(1, 4), twice)), 246);
  CHECK_EQ(digits(views::filter(views::iota(1, 7), even)), 246);
  CHECK_EQ(digits(views::take(views::iota(1, 9), 3)), 123);
  CHECK_EQ(digits(views::drop(views::iota(1, 6), 3)), 45);
  CHECK_EQ(digits(views::reverse(views::iota(1, 5))), 4321);
  CHECK_EQ(digits(views::take_while(views::iota(1, 9), small)), 12);
  CHECK_EQ(digits(views::drop_while(views::iota(1, 6), small)), 345);
  CHECK_EQ(digits(views::stride(views::iota(1, 8), 3)), 147);
  CHECK_EQ(digits(views::concat(views::iota(1, 3), views::iota(7, 9))), 1278);
  CHECK_EQ(digits(views::concat(views::single(1), views::single(2), views::single(3))), 123);
}

constexpr void pairs() safe {
  int total = 0;
  for (std2::pair<std::size_t, int> item : views::enumerate(views::iota(5, 8)))
    total = total * 100 + static_cast<int>(item.first) * 10 + item.second;
  CHECK_EQ(total, 51627);
  total = 0;
  for (std2::pair<int, int> both : views::zip(views::iota(1, 4), views::iota(7)))
    total = total * 100 + both.first * 10 + both.second;
  CHECK_EQ(total, 172839);
  total = 0;
  for ((int, int, int) three : views::zip(views::iota(1, 3), views::repeat(0), views::iota(8)))
    total = total * 1000 + three.0 * 100 + three.1 * 10 + three.2;
  CHECK_EQ(total, 108209);
}

constexpr void state() safe {
  // Running totals: 1, 3, 6.
  CHECK_EQ(digits(views::scan(views::iota(1, 4), 0,
                              [](int^ total, int x) safe -> std2::optional<int> {
                                *total += x;
                                return .some(*total);
                              })), 136);
  auto p = views::peekable(views::iota(1, 4));
  CHECK_EQ(*mut p.peek().or_panic(), 1);
  CHECK_EQ(mut p.next().or_panic(), 1);
  CHECK(mut p.next_if(even).is_some());
  CHECK(mut p.next_if(even).is_none());
  CHECK_EQ(mut p.next().or_panic(), 3);
  CHECK(mut p.next().is_none());
  // by_ref takes some items and leaves the rest.
  auto it = views::iota(1, 6);
  CHECK_EQ(digits(views::take(views::by_ref(^it), 2)), 12);
  CHECK_EQ(digits(rel it), 345);
}

constexpr void consuming() safe {
  CHECK_EQ(std2::count(views::iota(0, 7)), 7u);
  CHECK_EQ(std2::sum(views::iota(1, 5)), 10);
  CHECK_EQ(std2::product(views::iota(1, 5)), 24);
  CHECK_EQ(std2::checked_sum(views::iota(1, 5)).unwrap_or(0), 10);
  CHECK(std2::checked_product(views::repeat(1000000, 3)).is_none());
  CHECK_EQ(std2::fold_left(views::iota(1, 4), 100, [](int a, int x) safe { return a - x; }), 94);
  CHECK(std2::any_of(views::iota(1, 4), even));
  CHECK(!std2::all_of(views::iota(1, 4), even));
  CHECK(std2::none_of(views::single(3), even));
  CHECK_EQ(std2::find_if(views::iota(5, 9), even).unwrap_or(0), 6);
  CHECK(std2::find_if(views::single(3), even).is_none());
  CHECK_EQ(std2::position(views::iota(5, 9), even).unwrap_or(99), 1u);
  CHECK_EQ(std2::min(views::iota(3, 6)).unwrap_or(0), 3);
  CHECK_EQ(std2::max(views::iota(3, 6)).unwrap_or(0), 5);
  CHECK(std2::max(views::empty<int>()).is_none());
  CHECK_EQ(std2::min_by_key(views::iota(3, 6), [](const int^ x) safe { return -*x; }).unwrap_or(0), 5);
  CHECK_EQ(std2::max_by_key(views::iota(3, 6), [](const int^ x) safe { return -*x; }).unwrap_or(0), 3);
}

constexpr void over_slices() safe {
  [int; 5] a{1, 2, 3, 4, 5};
  const [int; dyn]^ s = ^const a;
  int total = 0;
  for (const int^ x : std2::slice_iterator<const int>(s)) total = total * 10 + *x;
  CHECK_EQ(total, 12345);
  total = 0;
  for (const int^ x : views::reverse(std2::slice_iterator<const int>(s))) total = total * 10 + *x;
  CHECK_EQ(total, 54321);
  CHECK_EQ(std2::count(views::filter(std2::slice_iterator<const int>(s),
                                     [](const int^ const^ x) safe { return **x > 2; })), 3u);
}

ALSO_CONSTANT(sources);
ALSO_CONSTANT(adaptors);
ALSO_CONSTANT(pairs);
ALSO_CONSTANT(state);
ALSO_CONSTANT(consuming);
ALSO_CONSTANT(over_slices);

int main() safe {
  sources();
  adaptors();
  pairs();
  state();
  consuming();
  over_slices();
  return 0;
}
