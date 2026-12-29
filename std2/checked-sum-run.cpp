// checked_sum and checked_product return none where sum and product panic:
// when a total of integers doesn't fit in their type. Both outcomes are
// handled with a match, and the program must end normally.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>
#include <climits>
#include <cstdint>

using namespace std2;

long long total_or(optional<int> o, long long otherwise) safe {
  return match (o) {
    .some(n) => static_cast<long long>(n);
    .none    => otherwise;
  };
}

int main() safe {
  vector<int> small = {1, 2, 3, 4};
  assert(total_or(checked_sum(small.iter()), -1) == 10);
  assert(total_or(checked_product(small.iter()), -1) == 24);
  // The same answers as sum and product where those don't panic.
  assert(checked_sum(small.iter()).or_panic() == sum(small.iter()));
  assert(checked_product(small.iter()).or_panic() == product(small.iter()));

  // No items: zero and one.
  vector<int> none;
  assert(total_or(checked_sum(none.iter()), -1) == 0);
  assert(total_or(checked_product(none.iter()), -1) == 1);

  // Just inside the range, and one past each end.
  vector<int> top = {INT_MAX - 1, 1};
  assert(total_or(checked_sum(top.iter()), -1) == INT_MAX);
  mut top.push_back(1);
  assert(total_or(checked_sum(top.iter()), -1) == -1);
  vector<int> bottom = {INT_MIN + 1, -1};
  assert(total_or(checked_sum(bottom.iter()), 7) == INT_MIN);
  mut bottom.push_back(-1);
  assert(total_or(checked_sum(bottom.iter()), 7) == 7);
  // A total that leaves the range and would come back is none all the same.
  vector<int> back = {INT_MAX, 1, -5};
  assert(checked_sum(back.iter()).is_none());

  vector<int> halves = {65536, 32767};
  assert(total_or(checked_product(halves.iter()), -1) == 65536LL * 32767);
  vector<int> wide = {65536, 32768};
  assert(total_or(checked_product(wide.iter()), -1) == -1);
  vector<int> negated = {INT_MIN, -1};
  assert(checked_product(negated.iter()).is_none());
  vector<int> zero = {INT_MAX, INT_MAX, 0};
  assert(checked_product(zero.iter()).is_none());  // overflows before the zero

  // Items by value, and other integer types.
  assert(checked_sum(views::iota(1, 101)).or_panic() == 5050);
  assert(checked_product(views::iota(1, 13)).or_panic() == 479001600);
  assert(checked_product(views::iota(1, 14)).is_none());  // 13! is more than an int
  vector<std::uint8_t> bytes = {200, 55};
  assert(checked_sum(bytes.iter()).or_panic() == 255);
  mut bytes.push_back(1);
  assert(checked_sum(bytes.iter()).is_none());
  vector<std::int64_t> big = {INT64_MAX, 1};
  assert(checked_sum(big.iter()).is_none());

  // Floating point never overflows to a panic, so it is never none.
  vector<double> reals = {1e308, 1e308};
  assert(checked_sum(reals.iter()).is_some());
  assert(checked_product(reals.iter()).is_some());
}
