// std2::atomic: every operation's return value and effect, for several
// integer widths and for bool; compare_exchange hit and miss, the weak form
// in a loop; atomic_flag.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

// The arithmetic operations, at a given width.
template<class T>
void arithmetic() safe {
  std2::atomic<T> a(T(10));
  CHECK_EQ(a.load(), T(10));

  // fetch_* give the value before, *_fetch the value after.
  CHECK_EQ(a.fetch_add(T(5)), T(10));
  CHECK_EQ(a.load(), T(15));
  CHECK_EQ(a.add_fetch(T(5)), T(20));
  CHECK_EQ(a.load(), T(20));
  CHECK_EQ(a.fetch_sub(T(3)), T(20));
  CHECK_EQ(a.load(), T(17));
  CHECK_EQ(a.sub_fetch(T(7)), T(10));
  CHECK_EQ(a.load(), T(10));

  CHECK_EQ(a++, T(10));
  CHECK_EQ(a.load(), T(11));
  CHECK_EQ(++a, T(12));
  CHECK_EQ(a--, T(12));
  CHECK_EQ(a.load(), T(11));
  CHECK_EQ(--a, T(10));

  a.store(T(42));
  CHECK_EQ(a.load(), T(42));
  CHECK_EQ(a.exchange(T(7)), T(42));
  CHECK_EQ(a.load(), T(7));

  // The orders are accepted on every operation.
  a.store(T(1), std::memory_order_relaxed);
  CHECK_EQ(a.load(std::memory_order_acquire), T(1));
  CHECK_EQ(a.fetch_add(T(1), std::memory_order_relaxed), T(1));
  CHECK_EQ(a.add_fetch(T(1), std::memory_order_relaxed), T(3));
  CHECK_EQ(a.fetch_sub(T(1), std::memory_order_acq_rel), T(3));
  CHECK_EQ(a.sub_fetch(T(1), std::memory_order_release), T(1));
  CHECK_EQ(a.exchange(T(9), std::memory_order_acq_rel), T(1));
}

template<class T>
void bits() safe {
  std2::atomic<T> a(T(0b1100));
  CHECK_EQ(a.fetch_and(T(0b1010)), T(0b1100));
  CHECK_EQ(a.load(), T(0b1000));
  CHECK_EQ(a.fetch_or(T(0b0011)), T(0b1000));
  CHECK_EQ(a.load(), T(0b1011));
  CHECK_EQ(a.fetch_xor(T(0b1111)), T(0b1011));
  CHECK_EQ(a.load(), T(0b0100));
  CHECK_EQ(a.fetch_and(T(0), std::memory_order_relaxed), T(0b0100));
  CHECK_EQ(a.fetch_or(T(1), std::memory_order_relaxed), T(0));
  CHECK_EQ(a.fetch_xor(T(1), std::memory_order_relaxed), T(1));
  CHECK_EQ(a.load(), T(0));
}

template<class T>
void compare_exchange() safe {
  std2::atomic<T> a(T(5));

  // A miss stores nothing and reports the value found.
  T expected = T(4);
  CHECK(!a.compare_exchange_strong(^expected, T(9)));
  CHECK_EQ(expected, T(5));
  CHECK_EQ(a.load(), T(5));

  // A hit stores the new value and leaves expected alone.
  CHECK(a.compare_exchange_strong(^expected, T(9)));
  CHECK_EQ(expected, T(5));
  CHECK_EQ(a.load(), T(9));

  // The weak form may fail when the values match, so it goes in a loop; a
  // real miss still reports the value found.
  T seen = T(0);
  CHECK(!a.compare_exchange_weak(^seen, T(1)));
  CHECK_EQ(seen, T(9));
  while (!a.compare_exchange_weak(^seen, T(10))) { }
  CHECK_EQ(seen, T(9));
  CHECK_EQ(a.load(), T(10));

  T again = T(10);
  CHECK(a.compare_exchange_strong(^again, T(11), std::memory_order_acq_rel));
  while (!a.compare_exchange_weak(^again, T(12), std::memory_order_relaxed)) { }
  CHECK_EQ(a.load(), T(12));
}

// Arithmetic wraps at the width, as std::atomic does.
void wraps() safe {
  std2::atomic<unsigned char> a(static_cast<unsigned char>(255));
  CHECK_EQ(a.fetch_add(static_cast<unsigned char>(1)), static_cast<unsigned char>(255));
  CHECK_EQ(a.load(), static_cast<unsigned char>(0));
  CHECK_EQ(a.fetch_sub(static_cast<unsigned char>(1)), static_cast<unsigned char>(0));
  CHECK_EQ(a.load(), static_cast<unsigned char>(255));
}

void boolean() safe {
  std2::atomic<bool> b(false);
  CHECK(!b.load());
  b.store(true);
  CHECK(b.load());
  CHECK(b.exchange(false));
  CHECK(!b.load());
  bool expected = true;
  CHECK(!b.compare_exchange_strong(^expected, true));
  CHECK(!expected);
  CHECK(b.compare_exchange_strong(^expected, true));
  CHECK(b.load());
  while (!b.compare_exchange_weak(^expected, false)) expected = true;
  CHECK(!b.load());
}

// The default value is T().
void default_value() safe {
  std2::atomic<int> a{};
  CHECK_EQ(a.load(), 0);
  std2::atomic<bool> b{};
  CHECK(!b.load());
}

// An atomic relocates with its value.
void relocates() safe {
  std2::atomic<int> a(3);
  std2::atomic<int> b = rel a;
  CHECK_EQ(b.load(), 3);
}

void flag() safe {
  std2::atomic_flag f{};
  CHECK(!f.test());
  CHECK(!f.test_and_set());
  CHECK(f.test());
  CHECK(f.test_and_set());
  CHECK(f.test());
  f.clear();
  CHECK(!f.test());
  CHECK(!f.test_and_set(std::memory_order_acquire));
  CHECK(f.test(std::memory_order_relaxed));
  f.clear(std::memory_order_release);
  CHECK(!f.test());
}

int main() safe {
  arithmetic<signed char>();
  arithmetic<short>();
  arithmetic<int>();
  arithmetic<unsigned>();
  arithmetic<long>();
  arithmetic<unsigned long long>();
  arithmetic<std::size_t>();
  bits<unsigned char>();
  bits<int>();
  bits<unsigned long>();
  compare_exchange<short>();
  compare_exchange<int>();
  compare_exchange<unsigned long>();
  wraps();
  boolean();
  default_value();
  relocates();
  flag();
  return 0;
}
