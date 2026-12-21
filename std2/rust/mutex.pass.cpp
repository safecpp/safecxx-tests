// Translated from rust-lang/rust library/std/tests/sync/mutex.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 4 of the file's 10 #[test] functions and macro-defined tests that apply
// are translated; counted with each nonpoison_and_poison_unwrap_test! as
// one test, the file has 26 and 4 are translated. std2 panics abort, so
// there is no poisoning and maybe_unwrap is nothing. The channels of the
// original are a std2::latch, and each closure given to thread::spawn is a
// named function. Not translated:
//   - std2::mutex has no such function: into_inner (test_into_inner,
//     test_into_inner_drop), get_mut, get_cloned, set (test_set,
//     test_set_drop), replace, with_mut (test_mutex_with_mut), mapped
//     guards (test_mapping_mapped_guard), unsized contents
//     (test_mutex_unsized).
//   - poisoning and unwinding: test_panics,
//     test_mutex_arc_access_in_unwind, the 8 *_poison tests and
//     panic_while_mapping_unlocked_poison.
//   - a property of Rust types: test_needs_drop.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

// Rust's unit type `()`.
struct unit_type { };

void smoke() safe {
  std2::mutex<unit_type> m(unit_type{});
  { auto guard = m.lock(); }
  { auto guard = m.lock(); }
}

const unsigned J = 1000;
const unsigned K = 3;

void inc(const std2::mutex<unsigned>^ m) safe {
  for (unsigned i = 0; i < J; ++i) {
    auto guard = m.lock();
    *mut guard += 1;
  }
}

void inc_and_report(std2::arc<std2::mutex<unsigned>> m2, std2::arc<std2::latch> tx2) safe {
  inc(*m2);
  tx2->count_down();
}

void lots_and_lots() safe {
  std2::arc<std2::mutex<unsigned>> m(std2::mutex<unsigned>(0));
  std2::arc<std2::latch> tx(std2::latch(2 * K));
  for (unsigned i = 0; i < K; ++i) {
    std2::thread a(inc_and_report, cpy m, cpy tx);
    std2::thread b(inc_and_report, cpy m, cpy tx);
  }
  tx->wait();
  CHECK_EQ(*m->lock(), J * K * 2);
  // The threads are not joined in the original; wait for them to let go of
  // the shared state so that it is freed before the test ends.
  while (m.strong_count() != 1 || tx.strong_count() != 1) std2::this_thread::yield();
}

void try_lock() safe {
  std2::mutex<unit_type> m(unit_type{});
  auto guard = m.try_lock().or_panic();
  *mut guard = unit_type{};
}

void nested_reader(std2::arc<std2::mutex<std2::arc<std2::mutex<int>>>> arc2, std2::arc<std2::latch> tx) safe {
  auto lock = arc2->lock();
  auto lock2 = (*lock)->lock();
  CHECK_EQ(*lock2, 1);
  tx->count_down();
}

void test_mutex_arc_nested() safe {
  // Tests nested mutexes and access
  // to underlying data.
  std2::arc<std2::mutex<int>> arc(std2::mutex<int>(1));
  std2::arc<std2::mutex<std2::arc<std2::mutex<int>>>> arc2(std2::mutex<std2::arc<std2::mutex<int>>>(rel arc));
  std2::arc<std2::latch> rx(std2::latch(1));
  std2::thread _t(nested_reader, cpy arc2, cpy rx);
  rx->wait();
  _t rel.join();
}

int main() safe {
  smoke();
  lots_and_lots();
  try_lock();
  test_mutex_arc_nested();
  return 0;
}
