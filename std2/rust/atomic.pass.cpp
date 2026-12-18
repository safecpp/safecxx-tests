// Translated from rust-lang/rust library/coretests/tests/atomic.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 11 of the file's 43 tests are translated. compare_exchange in std2 takes
// the expected value by mutable borrow and returns whether it stored:
// Ok(v) is "returned true, expected still v" and Err(v) is "returned false,
// expected now v". It takes one ordering, not a success and a failure
// ordering, so atomic_compare_exchange makes one call for each ordering
// where the original makes one for each pair. The statics of the original
// are locals here. Not translated:
//   - std2::atomic has no such function: fetch_nand (bool_nand, uint_nand,
//     int_nand, atomic_nand), fetch_min and fetch_max (uint_min, uint_max,
//     int_min, int_max, atomic_min, atomic_umin, atomic_max, atomic_umax),
//     get_mut (atomic_access_bool), atomic pointers (4 ptr_* tests),
//     volatile access, From (atomic_const_from).
//   - bit operations on atomic<bool>, which std::atomic<bool> does not
//     have: bool_and, atomic_and_or, atomic_xor.
//   - statics: static_init.
//   - layout of Rust's types: atomic_alignment.
//   - the 8 #[should_panic] tests for orderings that are not allowed on an
//     operation (store with Acquire, load with Release, and so on): std2
//     passes the ordering to std::atomic without a check (reported).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstdint>

#include "../unit/Inputs/check.h"

#feature on safety

void bool_() safe {
  std2::atomic<bool> a(false);
  bool expected = false;
  CHECK(a.compare_exchange_strong(^expected, true));
  CHECK_EQ(expected, false);
  expected = false;
  CHECK(!a.compare_exchange_strong(^expected, true));
  CHECK_EQ(expected, true);

  a.store(false);
  expected = false;
  CHECK(a.compare_exchange_strong(^expected, true));
  CHECK_EQ(expected, false);
}

void uint_and() safe {
  std2::atomic<std::size_t> x(0xf731);
  CHECK_EQ(x.fetch_and(0x137f), 0xf731u);
  CHECK_EQ(x.load(), std::size_t(0xf731 & 0x137f));
}

void uint_or() safe {
  std2::atomic<std::size_t> x(0xf731);
  CHECK_EQ(x.fetch_or(0x137f), 0xf731u);
  CHECK_EQ(x.load(), std::size_t(0xf731 | 0x137f));
}

void uint_xor() safe {
  std2::atomic<std::size_t> x(0xf731);
  CHECK_EQ(x.fetch_xor(0x137f), 0xf731u);
  CHECK_EQ(x.load(), std::size_t(0xf731 ^ 0x137f));
}

void int_and() safe {
  std2::atomic<std::ptrdiff_t> x(0xf731);
  CHECK_EQ(x.fetch_and(0x137f), 0xf731);
  CHECK_EQ(x.load(), std::ptrdiff_t(0xf731 & 0x137f));
}

void int_or() safe {
  std2::atomic<std::ptrdiff_t> x(0xf731);
  CHECK_EQ(x.fetch_or(0x137f), 0xf731);
  CHECK_EQ(x.load(), std::ptrdiff_t(0xf731 | 0x137f));
}

void int_xor() safe {
  std2::atomic<std::ptrdiff_t> x(0xf731);
  CHECK_EQ(x.fetch_xor(0x137f), 0xf731);
  CHECK_EQ(x.load(), std::ptrdiff_t(0xf731 ^ 0x137f));
}

void atomic_compare_exchange() safe {
  std2::atomic<std::ptrdiff_t> ATOMIC(0);
  std::ptrdiff_t expected = 0;
  expected = 0; ATOMIC.compare_exchange_strong(^expected, 1, std::memory_order_relaxed);
  expected = 0; ATOMIC.compare_exchange_strong(^expected, 1, std::memory_order_acquire);
  expected = 0; ATOMIC.compare_exchange_strong(^expected, 1, std::memory_order_release);
  expected = 0; ATOMIC.compare_exchange_strong(^expected, 1, std::memory_order_acq_rel);
  expected = 0; ATOMIC.compare_exchange_strong(^expected, 1, std::memory_order_seq_cst);
  expected = 0; ATOMIC.compare_exchange_weak(^expected, 1, std::memory_order_relaxed);
  expected = 0; ATOMIC.compare_exchange_weak(^expected, 1, std::memory_order_acquire);
  expected = 0; ATOMIC.compare_exchange_weak(^expected, 1, std::memory_order_release);
  expected = 0; ATOMIC.compare_exchange_weak(^expected, 1, std::memory_order_acq_rel);
  expected = 0; ATOMIC.compare_exchange_weak(^expected, 1, std::memory_order_seq_cst);
}

void atomic_swap() safe {
  std2::atomic<bool> ATOMIC(false);
  CHECK_EQ(ATOMIC.exchange(true, std::memory_order_relaxed), false);
  CHECK_EQ(ATOMIC.exchange(false, std::memory_order_acquire), true);
  CHECK_EQ(ATOMIC.exchange(true, std::memory_order_release), false);
  CHECK_EQ(ATOMIC.exchange(false, std::memory_order_acq_rel), true);
  CHECK_EQ(ATOMIC.exchange(true, std::memory_order_seq_cst), false);
}

void atomic_add() safe {
  std2::atomic<std::uint8_t> ATOMIC(0);
  CHECK_EQ(ATOMIC.fetch_add(1, std::memory_order_relaxed), 0);
  CHECK_EQ(ATOMIC.fetch_add(1, std::memory_order_acquire), 1);
  CHECK_EQ(ATOMIC.fetch_add(1, std::memory_order_release), 2);
  CHECK_EQ(ATOMIC.fetch_add(1, std::memory_order_acq_rel), 3);
  CHECK_EQ(ATOMIC.fetch_add(1, std::memory_order_seq_cst), 4);
  CHECK_EQ(ATOMIC.load(std::memory_order_relaxed), 5);
}

void atomic_sub() safe {
  std2::atomic<std::uint8_t> ATOMIC(5);
  CHECK_EQ(ATOMIC.fetch_sub(1, std::memory_order_relaxed), 5);
  CHECK_EQ(ATOMIC.fetch_sub(1, std::memory_order_acquire), 4);
  CHECK_EQ(ATOMIC.fetch_sub(1, std::memory_order_release), 3);
  CHECK_EQ(ATOMIC.fetch_sub(1, std::memory_order_acq_rel), 2);
  CHECK_EQ(ATOMIC.fetch_sub(1, std::memory_order_seq_cst), 1);
  CHECK_EQ(ATOMIC.load(std::memory_order_relaxed), 0);
}

int main() safe {
  bool_();
  uint_and();
  uint_or();
  uint_xor();
  int_and();
  int_or();
  int_xor();
  atomic_compare_exchange();
  atomic_swap();
  atomic_add();
  atomic_sub();
  return 0;
}
