// Translated from rust-lang/rust library/alloctests/tests/sync.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 8 of the file's 45 tests are translated. (library/alloctests/tests/arc.rs,
// 21 tests, has none that std2 can express: they are the unsized, iterator,
// allocator and UniqueArc tests listed below for this file.) Not translated:
//   - std2::arc has no such function: get_mut (test_arc_get_mut,
//     test_weak_count_locked), try_unwrap, into_inner, into_raw / from_raw
//     (4), make_mut (3 test_cowarc_* tests), ptr_eq, Weak::new
//     (test_new_weak), counts read through a weak reference (weak_counts),
//     new_cyclic (3), formatting (show_arc).
//   - unsized or dyn contents and conversions from other containers:
//     test_unsized, test_maybe_thin_unsized, test_from_str,
//     test_copy_from_slice, test_clone_from_slice (2), test_from_box_* (5),
//     test_from_vec, test_downcast, test_array_from_slice.
//   - needs a channel, and a vector sent to a thread: manually_share_arc.
//   - allocator parameters and Miri-only: arc_doesnt_leak_allocator,
//     arc_drop_dereferenceable_race.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

// Counts its drops in a counter shared with the test. The original holds a
// raw pointer to a counter on the test's stack; a std2::arc cannot hold a
// value that borrows a local, so the counter is shared through an arc.
struct Canary {
  std2::arc<std2::atomic<std::size_t>> count;
  ~Canary() safe { count->fetch_add(1); }
};

void test_live() safe {
  std2::arc<int> x(5);
  auto y = x.downgrade();
  CHECK(y.upgrade().is_some());
}

void test_dead() safe {
  std2::arc<int> x(5);
  auto y = x.downgrade();
  drp x;
  CHECK(y.upgrade().is_none());
}

struct Cycle {
  std2::mutex<std2::optional<std2::arc<Cycle>::weak>> x;
};

void weak_self_cyclic() safe {
  std2::arc<Cycle> a(Cycle{std2::mutex<std2::optional<std2::arc<Cycle>::weak>>(.none)});
  std2::arc<Cycle>::weak b = (cpy a).downgrade();
  {
    auto guard = a->x.lock();
    *mut guard = .some(rel b);
  }
  // hopefully we don't double-free (or leak)...
}

void drop_arc() safe {
  std2::arc<std2::atomic<std::size_t>> canary(std2::atomic<std::size_t>(0));
  std2::arc<Canary> x(Canary{cpy canary});
  drp x;
  CHECK(canary->load(std::memory_order_acquire) == 1);
}

void drop_arc_weak() safe {
  std2::arc<std2::atomic<std::size_t>> canary(std2::atomic<std::size_t>(0));
  std2::arc<Canary> arc(Canary{cpy canary});
  auto arc_weak = arc.downgrade();
  CHECK(canary->load(std::memory_order_acquire) == 0);
  drp arc;
  CHECK(canary->load(std::memory_order_acquire) == 1);
  drp arc_weak;
}

void test_strong_count() safe {
  std2::arc<int> a(0);
  CHECK(a.strong_count() == 1);
  auto w = a.downgrade();
  CHECK(a.strong_count() == 1);
  std2::arc<int> b = w.upgrade().expect("");
  CHECK(b.strong_count() == 2);
  CHECK(a.strong_count() == 2);
  drp w;
  drp a;
  CHECK(b.strong_count() == 1);
  std2::arc<int> c = cpy b;
  CHECK(b.strong_count() == 2);
  CHECK(c.strong_count() == 2);
}

void test_weak_count() safe {
  std2::arc<int> a(0);
  CHECK(a.strong_count() == 1);
  CHECK(a.weak_count() == 0);
  auto w = a.downgrade();
  CHECK(a.strong_count() == 1);
  CHECK(a.weak_count() == 1);
  auto x = cpy w;
  CHECK(a.weak_count() == 2);
  drp w;
  drp x;
  CHECK(a.strong_count() == 1);
  CHECK(a.weak_count() == 0);
  std2::arc<int> c = cpy a;
  CHECK(a.strong_count() == 2);
  CHECK(a.weak_count() == 0);
  auto d = c.downgrade();
  CHECK(c.weak_count() == 1);
  CHECK(c.strong_count() == 2);

  drp a;
  drp c;
  drp d;
}

void test_from_owned() safe {
  int foo = 123;
  std2::arc<int> foo_arc(foo);
  CHECK(123 == *foo_arc);
}

int main() safe {
  test_live();
  test_dead();
  weak_self_cyclic();
  drop_arc();
  drop_arc_weak();
  test_strong_count();
  test_weak_count();
  test_from_owned();
  return 0;
}
