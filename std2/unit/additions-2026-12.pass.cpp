// string::push_back; vector::swap and swap_remove; deque::get and swap;
// set::first and last; checked_div, checked_rem, checked_neg, wrapping_neg,
// lcm, has_single_bit, bit_floor, bit_ceil; the interface impls of stack,
// queue and time_point; and a const object of a type with interior
// mutability, which must be writable at every optimization level.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt
// RUN: %t.opt

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;

// Constant-initialized const objects that are written through shared
// borrows.
const std2::atomic<int> hits(0);
thread_local const std2::cell<int> last_value(7);

void interior() safe {
  hits.fetch_add(1);
  hits.fetch_add(1);
  CHECK_EQ(hits.load(), 2);
  CHECK_EQ(last_value.get(), 7);
  last_value.set(9);
  CHECK_EQ(last_value.get(), 9);
}

void strings() safe {
  std2::string s("ab");
  mut s.push_back('c');
  mut s.push_back('!');
  CHECK(s.str() == sv("abc!"));
}

void vectors() safe {
  std2::vector<std2::string> v{};
  mut v.push_back(std2::string("a"));
  mut v.push_back(std2::string("b"));
  mut v.push_back(std2::string("c"));
  mut v.push_back(std2::string("d"));
  mut v.swap(0, 3);
  CHECK(v[0].str() == sv("d"));
  CHECK(v[3].str() == sv("a"));
  mut v.swap(1, 1);
  CHECK(v[1].str() == sv("b"));

  std2::string removed = mut v.swap_remove(0);
  CHECK(removed.str() == sv("d"));
  CHECK_EQ(v.size(), 3u);
  CHECK(v[0].str() == sv("a"));
  CHECK(v[1].str() == sv("b"));
  CHECK(v[2].str() == sv("c"));

  std2::string last = mut v.swap_remove(2);
  CHECK(last.str() == sv("c"));
  CHECK_EQ(v.size(), 2u);
}

void deques() safe {
  std2::deque<std2::string> d{};
  mut d.push_back(std2::string("b"));
  mut d.push_back(std2::string("c"));
  mut d.push_front(std2::string("a"));
  CHECK(d.get(0).or_panic().str() == sv("a"));
  CHECK(d.get(2).or_panic().str() == sv("c"));
  CHECK(d.get(3).is_none());
  mut d.swap(0, 2);
  CHECK(d[0].str() == sv("c"));
  CHECK(d[1].str() == sv("b"));
  CHECK(d[2].str() == sv("a"));
}

void sets() safe {
  std2::set<int> s{};
  CHECK(s.first().is_none());
  CHECK(s.last().is_none());
  mut s.insert(5);
  mut s.insert(-2);
  mut s.insert(9);
  CHECK_EQ(*s.first().or_panic(), -2);
  CHECK_EQ(*s.last().or_panic(), 9);
}

constexpr void numerics() safe {
  const int lowest = -2147483647 - 1;
  CHECK_EQ(std2::checked_div(7, 2).or_panic(), 3);
  CHECK_EQ(std2::checked_div(-7, 2).or_panic(), -3);
  CHECK(std2::checked_div(7, 0).is_none());
  CHECK(std2::checked_div(lowest, -1).is_none());
  CHECK_EQ(std2::checked_div(7u, 2u).or_panic(), 3u);
  CHECK(std2::checked_div(7u, 0u).is_none());

  CHECK_EQ(std2::checked_rem(7, 2).or_panic(), 1);
  CHECK_EQ(std2::checked_rem(-7, 2).or_panic(), -1);
  CHECK(std2::checked_rem(7, 0).is_none());
  CHECK(std2::checked_rem(lowest, -1).is_none());

  CHECK_EQ(std2::checked_neg(5).or_panic(), -5);
  CHECK(std2::checked_neg(lowest).is_none());
  CHECK_EQ(std2::checked_neg(0u).or_panic(), 0u);
  CHECK(std2::checked_neg(1u).is_none());
  CHECK_EQ(std2::wrapping_neg(5), -5);
  CHECK_EQ(std2::wrapping_neg(lowest), lowest);
  CHECK_EQ(std2::wrapping_neg(1u), 0xffffffffu);

  CHECK_EQ(std2::lcm(4u, 6u).or_panic(), 12u);
  CHECK_EQ(std2::lcm(0u, 6u).or_panic(), 0u);
  CHECK_EQ(std2::lcm(7u, 7u).or_panic(), 7u);
  CHECK(std2::lcm(4000000000u, 3999999999u).is_none());

  CHECK(std2::has_single_bit(1u));
  CHECK(std2::has_single_bit(64u));
  CHECK(!std2::has_single_bit(0u));
  CHECK(!std2::has_single_bit(6u));

  CHECK_EQ(std2::bit_floor(0u), 0u);
  CHECK_EQ(std2::bit_floor(1u), 1u);
  CHECK_EQ(std2::bit_floor(5u), 4u);
  CHECK_EQ(std2::bit_floor(8u), 8u);
  CHECK_EQ(std2::bit_floor(0xffffffffu), 0x80000000u);

  CHECK_EQ(std2::bit_ceil(0u).or_panic(), 1u);
  CHECK_EQ(std2::bit_ceil(1u).or_panic(), 1u);
  CHECK_EQ(std2::bit_ceil(5u).or_panic(), 8u);
  CHECK_EQ(std2::bit_ceil(8u).or_panic(), 8u);
  CHECK_EQ(std2::bit_ceil(0x80000000u).or_panic(), 0x80000000u);
  CHECK(std2::bit_ceil(0x80000001u).is_none());
  CHECK(std2::bit_ceil(static_cast<unsigned char>(129)).is_none());
}

static_assert(impl<std2::stack<int>, std2::cloneable>);
static_assert(impl<std2::stack<int>, std2::default_value>);
static_assert(!impl<std2::stack<int^>, std2::cloneable>);
static_assert(impl<std2::queue<std2::string>, std2::cloneable>);
static_assert(impl<std2::chrono::time_point<std2::chrono::steady_clock>, std2::ordered>);

void adaptors() safe {
  std2::stack<int> s{};
  mut s.push(1);
  mut s.push(2);
  std2::stack<int> s2 = std2::clone(^const s);
  CHECK_EQ(mut s2.pop().or_panic(), 2);
  CHECK_EQ(s.size(), 2u);

  std2::queue<int> q{};
  mut q.push(1);
  mut q.push(2);
  std2::queue<int> q2 = std2::clone(^const q);
  CHECK_EQ(mut q2.pop().or_panic(), 1);
  CHECK_EQ(q.size(), 2u);
  CHECK(impl<std2::queue<int>, std2::default_value>::make().size() == 0u);

  auto before = std2::chrono::steady_clock::now();
  auto after = before + std2::chrono::seconds(1);
  CHECK(std2::compare(^const before, ^const after) == std2::ordering::less);
  CHECK(before.std2::equal::eq(^const before));
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(numerics);

int main() safe {
  interior();
  strings();
  vectors();
  deques();
  sets();
  numerics();
  adaptors();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
