// The algorithms on slices, over arrays, so that every check runs in a
// constant expression as well as in the program: ordering, searching,
// sorted searches, comparing, copying, rearranging, the pieces of a slice,
// and the iterators over arrays, slices and text. The other algorithm tests hold their data in a vector, which a
// constant expression can't make.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O1 %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

// The elements of a slice as a number, one decimal digit each.
constexpr int digits(const [int; dyn]^ s) safe {
  int n = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i) n = n * 10 + s[i];
  return n;
}

constexpr bool descending(const int^ a, const int^ b) safe { return *b < *a; }
constexpr int negated(const int^ a) safe { return -*a; }
constexpr bool odd(const int^ a) safe { return *a % 2 != 0; }

constexpr void ordering() safe {
  [int; 5] a{5, 3, 1, 4, 2};
  {
    [int; dyn]^ s = ^a;
    CHECK(!std2::is_sorted(s));
    std2::sort(s);
    CHECK(std2::is_sorted(s));
    CHECK_EQ(digits(s), 12345);
    std2::sort(s, descending);
    CHECK_EQ(digits(s), 54321);
    CHECK(std2::is_sorted(s, descending));
    std2::reverse(s);
    CHECK_EQ(digits(s), 12345);
    std2::sort_by_key(s, negated);
    CHECK_EQ(digits(s), 54321);
  }
}

constexpr void partial_orders() safe {
  [int; 6] a{6, 2, 5, 1, 4, 3};
  {
    [int; dyn]^ s = ^a;
    std2::partial_sort(s, 2);
    CHECK_EQ(s[0], 1);
    CHECK_EQ(s[1], 2);
    std2::nth_element(s, 3);
    CHECK_EQ(s[3], 4);
    CHECK(std2::try_partial_sort(s, 6));
    CHECK(!std2::try_partial_sort(s, 7));
    CHECK(std2::try_nth_element(s, 5));
    CHECK(!std2::try_nth_element(s, 6));
    std2::partial_sort(s, 3, descending);
    CHECK_EQ(s[0], 6);
    CHECK_EQ(s[2], 4);
    std2::nth_element(s, 0, descending);
    CHECK_EQ(s[0], 6);
  }
}

constexpr void searching() safe {
  [int; 6] a{4, 8, 15, 16, 23, 42};
  const [int; dyn]^ s = ^const a;
  CHECK(std2::contains(s, 15));
  CHECK(!std2::contains(s, 14));
  CHECK_EQ(std2::find(s, 16).unwrap_or(99), 3);
  CHECK(std2::find(s, 17).is_none());
  CHECK_EQ(std2::min_element(s).unwrap_or(99), 0);
  CHECK_EQ(std2::max_element(s).unwrap_or(99), 5);
  [int; 2] part_array{15, 16};
  const [int; dyn]^ part = ^const part_array;
  CHECK_EQ(std2::search(s, part).unwrap_or(99), 2);
  [int; 2] absent_array{16, 15};
  const [int; dyn]^ absent = ^const absent_array;
  CHECK(std2::search(s, absent).is_none());
  CHECK(std2::starts_with(s, std2::subslice(s, 0, 2)));
  CHECK(std2::ends_with(s, std2::subslice(s, 4, 6)));
  CHECK(!std2::starts_with(s, part));
  CHECK_EQ(std2::partition_point(s, [](const int^ v) safe { return *v < 16; }), 3);
}

constexpr void sorted_searches() safe {
  [int; 7] a{1, 3, 3, 3, 5, 7, 9};
  const [int; dyn]^ s = ^const a;
  CHECK_EQ(std2::lower_bound(s, 3), 1);
  CHECK_EQ(std2::upper_bound(s, 3), 4);
  CHECK(std2::binary_search(s, 7));
  CHECK(!std2::binary_search(s, 8));
  std2::pair<std::size_t, std::size_t> range = std2::equal_range(s, 3);
  CHECK_EQ(range.first, 1);
  CHECK_EQ(range.second, 4);
  [int; 4] down{9, 5, 5, 1};
  const [int; dyn]^ d = ^const down;
  CHECK_EQ(std2::lower_bound(d, 5, descending), 1);
  CHECK_EQ(std2::upper_bound(d, 5, descending), 3);
  CHECK(std2::binary_search(d, 1, descending));
  std2::pair<std::size_t, std::size_t> fives = std2::equal_range(d, 5, descending);
  CHECK_EQ(fives.second - fives.first, 2);
  // By a key: the elements are sorted by their negation, from -9 up.
  CHECK_EQ(std2::lower_bound_by_key(d, -5, negated), 1);
  CHECK_EQ(std2::upper_bound_by_key(d, -5, negated), 3);
}

constexpr void comparing() safe {
  [int; 3] a_array{1, 2, 3};
  [int; 3] b_array{1, 2, 3};
  [int; 3] c_array{1, 9, 3};
  const [int; dyn]^ a = ^const a_array;
  const [int; dyn]^ b = ^const b_array;
  const [int; dyn]^ c = ^const c_array;
  CHECK(std2::equal_elements(a, b));
  CHECK(!std2::equal_elements(a, c));
  CHECK(std2::mismatch(a, b).is_none());
  CHECK_EQ(std2::mismatch(a, c).unwrap_or(99), 1);
}

constexpr void copying() safe {
  [int; 4] a_array{1, 2, 3, 4};
  [int; 4] b_array{};
  [int; 2] shorter_array{};
  {
    [int; dyn]^ a = ^a_array;
    [int; dyn]^ b = ^b_array;
    [int; dyn]^ shorter = ^shorter_array;
    std2::copy(a, b);
    CHECK_EQ(digits(b), 1234);
    std2::fill(b, 7);
    CHECK_EQ(digits(b), 7777);
    std2::swap_ranges(a, b);
    CHECK_EQ(digits(a), 7777);
    CHECK_EQ(digits(b), 1234);
    CHECK(!std2::try_copy(a, shorter));
    CHECK(!std2::try_swap_ranges(a, shorter));
    CHECK(std2::try_copy(b, a));
    CHECK_EQ(digits(a), 1234);
  }
  CHECK_EQ(a_array[3], 4);
  int x = 1, y = 2;
  std2::swap(^x, ^y);
  CHECK_EQ(x * 10 + y, 21);
  CHECK_EQ(std2::exchange(^x, 5), 2);
  CHECK_EQ(x, 5);
  CHECK_EQ(std2::clamp(12, 0, 9), 9);
}

constexpr void rearranging() safe {
  [int; 5] a{1, 2, 3, 4, 5};
  {
    [int; dyn]^ s = ^a;
    std2::rotate(s, 2);
    CHECK_EQ(digits(s), 34512);
    CHECK(std2::try_rotate(s, 3));
    CHECK_EQ(digits(s), 12345);
    CHECK(!std2::try_rotate(s, 6));
    std::size_t odds = std2::partition(s, odd);
    CHECK_EQ(odds, 3);
    for (std::size_t i = 0; i < 5; ++i) CHECK_EQ(odd(s[i]), i < odds);
  }
}

constexpr void pieces() safe {
  [int; 6] a{1, 2, 3, 4, 5, 6};
  {
    const [int; dyn]^ s = ^const a;
    CHECK_EQ(*std2::first(s).or_panic(), 1);
    CHECK_EQ(*std2::last(s).or_panic(), 6);
    CHECK_EQ(*std2::get(s, 2).or_panic(), 3);
    CHECK(std2::get(s, 6).is_none());
    CHECK_EQ(digits(std2::subslice(s, 1, 4)), 234);
    CHECK(std2::checked_subslice(s, 4, 7).is_none());
    CHECK_EQ(digits(std2::checked_subslice(s, 4, 6).or_panic()), 56);
    [int; 3] front_array = std2::to_array<3>(std2::subslice(s, 0, 3)).or_panic();
    const [int; dyn]^ front = ^const front_array;
    CHECK_EQ(digits(front), 123);
  }
  {
    [int; dyn]^ s = ^a;
    auto halves = std2::split_at(s, 2);
    CHECK_EQ((*halves.first)~length, 2);
    CHECK_EQ((*halves.second)~length, 4);
    halves.first[0] = 9;
  }
  CHECK_EQ(a[0], 9);
  {
    [int; dyn]^ s = ^a;
    CHECK(std2::checked_split_at(s, 7).is_none());
  }
}

constexpr void pieces_in_turn() safe {
  [int; 6] a{1, 2, 3, 4, 5, 6};
  const [int; dyn]^ s = ^const a;
  int total = 0;
  int count = 0;
  for (const [int; dyn]^ chunk : std2::chunks(s, 4)) {
    total = total * 1000 + digits(chunk);
    ++count;
  }
  CHECK_EQ(count, 2);
  CHECK_EQ(total, 1234056);
  count = 0;
  total = 0;
  for (const [int; dyn]^ window : std2::windows(s, 5)) {
    total += digits(window);
    ++count;
  }
  CHECK_EQ(count, 2);
  CHECK_EQ(total, 12345 + 23456);
  count = 0;
  for (const [int; dyn]^ part : std2::split(s, [](const int^ v) safe { return *v == 3; })) {
    CHECK_EQ(digits(part), count == 0 ? 12 : 456);
    ++count;
  }
  CHECK_EQ(count, 2);
}

constexpr void iterating() safe {
  [int; 4] a{1, 2, 3, 4};
  int total = 0;
  // An array through a shared borrow and through a mutable one. By value
  // it is moved into an iterator that a constant expression can't hold.
  for (const int^ x : ^const a) total = total * 10 + *x;
  CHECK_EQ(total, 1234);
  for (int^ x : ^a) *x += 1;
  CHECK_EQ(a[0] * 10 + a[3], 25);
  // A slice, the same two ways.
  {
    const [int; dyn]^ s = ^const a;
    total = 0;
    for (const int^ x : s) total += *x;
    CHECK_EQ(total, 14);
  }
  {
    [int; dyn]^ m = ^a;
    for (int^ x : m) *x -= 1;
  }
  CHECK_EQ(a[0] * 10 + a[3], 14);
  // A slice_iterator: some elements, then the rest in one piece.
  const [int; dyn]^ s = ^const a;
  std2::slice_iterator<const int> it(s);
  CHECK_EQ(*mut it.next().or_panic(), 1);
  std2::slice_iterator<const int> rest = mut it.take_rest();
  CHECK(mut it.next().is_none());
  total = 0;
  for (const int^ x : ^const rest) total = total * 10 + *x;
  CHECK_EQ(total, 234);
  total = 0;
  for (const int^ x : ^rest) total += *x;
  CHECK_EQ(total, 9);
}

constexpr void pieces_from_the_back() safe {
  [int; 5] a{1, 2, 3, 4, 5};
  const [int; dyn]^ s = ^const a;
  int total = 0;
  for (const [int; dyn]^ chunk : std2::views::reverse(std2::chunks(s, 2)))
    total = total * 100 + digits(chunk);
  CHECK_EQ(total, 53412);
  total = 0;
  for (const [int; dyn]^ window : std2::views::reverse(std2::windows(s, 4)))
    total = total * 10000 + digits(window);
  CHECK_EQ(total, 23451234);
  // The chunks not yet given, in an iterator of their own.
  auto chunks = std2::chunks(s, 2);
  CHECK_EQ(digits(mut chunks.next().or_panic()), 12);
  auto rest = mut chunks.take_rest();
  CHECK(mut chunks.next().is_none());
  total = 0;
  for (const [int; dyn]^ chunk : rel rest) total = total * 100 + digits(chunk);
  CHECK_EQ(total, 3405);
  // The iterators through a borrow of them.
  auto again = std2::chunks(s, 2);
  std::size_t count = 0;
  for (const [int; dyn]^ chunk : ^const again) count += (*chunk)~length;
  for (const [int; dyn]^ chunk : ^again) count += (*chunk)~length;
  CHECK_EQ(count, 10u);
  auto windows = std2::windows(s, 2);
  count = 0;
  for (const [int; dyn]^ window : ^const windows) count += (*window)~length;
  for (const [int; dyn]^ window : ^windows) count += (*window)~length;
  CHECK_EQ(count, 16u);
}

constexpr void partial_orders_by() safe {
  [int; 6] a{6, 2, 5, 1, 4, 3};
  {
    [int; dyn]^ s = ^a;
    CHECK(std2::try_partial_sort(s, 2, descending));
    CHECK_EQ(s[0] * 10 + s[1], 65);
    CHECK(!std2::try_partial_sort(s, 7, descending));
    CHECK(std2::try_nth_element(s, 5, descending));
    CHECK_EQ(s[5], 1);
    CHECK(!std2::try_nth_element(s, 6, descending));
  }
}

constexpr void text_pieces() safe {
  std2::string_view text = "ab cd\nef";
  std::size_t count = 0;
  for (char32_t c : text.chars()) count += c == U'\n' ? 100 : 1;
  CHECK_EQ(count, 107u);
  count = 0;
  for (std2::string_view word : text.split_whitespace()) count = count * 10 + word.size();
  CHECK_EQ(count, 222u);
  count = 0;
  for (std2::string_view line : text.lines()) count = count * 10 + line.size();
  CHECK_EQ(count, 52u);
  count = 0;
  for (std2::string_view part : text.split(" ")) count = count * 10 + part.size();
  CHECK_EQ(count, 25u);
  // The same iterators through a borrow of them.
  auto chars = text.chars();
  auto words = text.split_whitespace();
  auto lines = text.lines();
  auto parts = text.split(" ");
  count = 0;
  for (char32_t c : ^const chars) ++count;
  for (char32_t c : ^chars) ++count;
  for (std2::string_view w : ^const words) ++count;
  for (std2::string_view w : ^words) ++count;
  for (std2::string_view l : ^const lines) ++count;
  for (std2::string_view l : ^lines) ++count;
  for (std2::string_view p : ^const parts) ++count;
  for (std2::string_view p : ^parts) ++count;
  CHECK_EQ(count, 16u + 6u + 4u + 4u);
  // Text from code units, checked.
  [char; 2] good{'o', 'k'};
  [char; 2] bad{'o', static_cast<char>(0xff)};
  const [char; dyn]^ good_units = ^const good;
  const [char; dyn]^ bad_units = ^const bad;
  CHECK(std2::checked_string_view(good_units).is_some());
  CHECK(std2::checked_string_view(bad_units).is_none());
}

ALSO_CONSTANT(iterating);
ALSO_CONSTANT(pieces_from_the_back);
ALSO_CONSTANT(partial_orders_by);
ALSO_CONSTANT(text_pieces);
ALSO_CONSTANT(ordering);
ALSO_CONSTANT(partial_orders);
ALSO_CONSTANT(searching);
ALSO_CONSTANT(sorted_searches);
ALSO_CONSTANT(comparing);
ALSO_CONSTANT(copying);
ALSO_CONSTANT(rearranging);
ALSO_CONSTANT(pieces);
ALSO_CONSTANT(pieces_in_turn);

int main() safe {
  iterating();
  pieces_from_the_back();
  partial_orders_by();
  text_pieces();
  ordering();
  partial_orders();
  searching();
  sorted_searches();
  comparing();
  copying();
  rearranging();
  pieces();
  pieces_in_turn();
  return 0;
}
