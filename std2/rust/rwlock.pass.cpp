// Translated from rust-lang/rust library/std/tests/sync/rwlock.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 4 of the file's 38 tests are translated, counting each
// nonpoison_and_poison_unwrap_test! as one test. RwLock is
// std2::shared_mutex: read is lock_shared, write is lock, try_write is
// try_lock. std2 panics abort, so there is no poisoning and maybe_unwrap is
// nothing. The channels of the original are a std2::latch, each closure
// given to thread::spawn is a named function, and the random generator of
// frob is a small linear congruential one. Differences in what is
// translated:
//   - smoke: the original holds two read guards on one thread at once. A
//     std2 thread that locks a mutex it already holds panics, in either
//     mode, so the two read guards are taken one after the other.
//   - nonpoison_test_rwlock_try_write: translated up to the mapped guard.
//     In std2 a try_lock from the thread holding the read guard is none
//     because of that same rule; the try from another thread is what shows
//     that a reader keeps writers out.
// Not translated:
//   - std2::shared_mutex has no such function: into_inner (2), get_cloned,
//     get_mut, set, replace, downgrade (test_downgrade_basic,
//     test_downgrade_observe, test_downgrade_atomic), mapped guards
//     (test_mapping_mapped_guard, test_mapped_read_guard_covariance), with
//     and with_mut (test_rwlock_with, test_rwlock_with_mut), unsized
//     contents (test_rwlock_unsized).
//   - poisoning and unwinding: test_rw_arc_access_in_unwind,
//     poison_test_rwlock_try_write, the 5 *_poison tests, the 8
//     test_rw_arc_*poison* tests and the 2 panic_while_mapping_* tests.
//   - properties of Rust types: test_needs_drop,
//     test_read_guard_covariance.
//   - leaks guards with mem::forget to count them: test_rwlock_max_readers.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

// Rust's unit type `()`.
struct unit_type { };

void smoke() safe {
  std2::shared_mutex<unit_type> l(unit_type{});
  { auto r = l.lock_shared(); }
  { auto w = l.lock(); }
  { auto r1 = l.lock_shared(); }
  { auto r2 = l.lock_shared(); }
  { auto w = l.lock(); }
}

const unsigned N = 10;
const unsigned M = 1000;

void frob_thread(std2::arc<std2::shared_mutex<unit_type>> r, std2::arc<std2::latch> tx, unsigned seed) safe {
  unsigned state = seed;
  for (unsigned i = 0; i < M; ++i) {
    state = state * 1664525u + 1013904223u;
    // True one time in N.
    if ((state >> 16) % N == 0) {
      auto w = r->lock();
    } else {
      auto g = r->lock_shared();
    }
  }
  tx->count_down();
}

void frob() safe {
  std2::arc<std2::shared_mutex<unit_type>> r(std2::shared_mutex<unit_type>(unit_type{}));
  std2::arc<std2::latch> tx(std2::latch(1u * N));
  for (unsigned i = 0; i < N; ++i) {
    std2::thread t(frob_thread, cpy r, cpy tx, i + 1);
  }
  tx->wait();
  // The threads are not joined in the original; wait for them to let go of
  // the shared state so that it is freed before the test ends.
  while (r.strong_count() != 1 || tx.strong_count() != 1) std2::this_thread::yield();
}

void rw_arc_writer(std2::arc<std2::shared_mutex<int>> arc2, std2::arc<std2::latch> tx) safe {
  {
    auto lock = arc2->lock();
    for (int i = 0; i < 10; ++i) {
      int tmp = *lock;
      *mut lock = -1;
      std2::this_thread::yield();
      *mut lock = tmp + 1;
    }
  }
  tx->count_down();
}

void rw_arc_reader(std2::arc<std2::shared_mutex<int>> arc3) safe {
  auto lock = arc3->lock_shared();
  CHECK(*lock >= 0);
}

void test_rw_arc() safe {
  std2::arc<std2::shared_mutex<int>> arc(std2::shared_mutex<int>(0));
  std2::arc<std2::latch> rx(std2::latch(1));
  std2::thread writer(rw_arc_writer, cpy arc, cpy rx);

  // Readers try to catch the writer in the act
  std2::vector<std2::thread> children{};
  for (int i = 0; i < 5; ++i) {
    mut children.push_back(std2::thread(rw_arc_reader, cpy arc));
  }

  // Wait for children to pass their asserts
  while (!children.empty()) {
    std2::thread r = (mut children.pop_back()).or_panic();
    r rel.join();
  }

  // Wait for writer to finish
  rx->wait();
  {
    auto lock = arc->lock_shared();
    CHECK_EQ(*lock, 10);
  }
  writer rel.join();
}

void try_write_elsewhere(std2::arc<std2::shared_mutex<long>> lock, std2::arc<std2::atomic<int>> got) safe {
  auto write_result = lock->try_lock();
  got->store(write_result.is_some() ? 1 : 0);
}

void test_rwlock_try_write() safe {
  std2::arc<std2::shared_mutex<long>> lock(std2::shared_mutex<long>(0));
  std2::arc<std2::atomic<int>> got(std2::atomic<int>(-1));
  auto read_guard = lock->lock_shared();

  CHECK(lock->try_lock().is_none());
  std2::thread t(try_write_elsewhere, cpy lock, cpy got);
  t rel.join();
  // try_write should not succeed while read_guard is in scope
  CHECK_EQ(got->load(), 0);

  drp read_guard;
}

int main() safe {
  smoke();
  frob();
  test_rw_arc();
  test_rwlock_try_write();
  return 0;
}
