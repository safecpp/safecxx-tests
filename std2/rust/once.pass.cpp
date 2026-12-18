// Translated from rust-lang/rust library/std/tests/sync/once.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 2 of the file's 7 tests are translated. Once is std2::once_flag with
// std2::call_once. The statics of the original are locals or members of a
// shared struct, the `static mut` boolean is an atomic, and the channel is a
// std2::latch. Not translated:
//   - poisoning and unwinding (call_once_force, catch_unwind): poison_bad,
//     wait_for_force_to_finish, wait_on_poisoned, wait_force_on_poisoned.
//   - std2::once_flag has no such function: wait (the test `wait`).
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void smoke_once() safe {
  std2::once_flag o{};
  std2::atomic<int> a(0);
  const std2::atomic<int>^ r = ^const a;
  std2::call_once(o, [r]() safe { r.fetch_add(1); });
  CHECK_EQ(a.load(), 1);
  std2::call_once(o, [r]() safe { r.fetch_add(1); });
  CHECK_EQ(a.load(), 1);
}

struct stampede {
  std2::once_flag o;
  std2::atomic<bool> run;
  std2::latch tx;
  stampede() safe : o(), run(false), tx(10) { }
};

void run_once(const stampede^ s) safe {
  std2::call_once(s->o, [s]() safe {
    CHECK(!s->run.load());
    s->run.store(true);
  });
  CHECK(s->run.load());
}

void stampede_thread(std2::arc<stampede> s) safe {
  for (int i = 0; i < 4; ++i) std2::this_thread::yield();
  run_once(^const *s);
  s->tx.count_down();
}

void stampede_once() safe {
  std2::arc<stampede> s(stampede{});
  for (int i = 0; i < 10; ++i) {
    std2::thread t(stampede_thread, cpy s);
  }
  run_once(^const *s);
  s->tx.wait();
  // The threads are not joined in the original; wait for them to let go of
  // the shared state so that it is freed before the test ends.
  while (s.strong_count() != 1) std2::this_thread::yield();
}

int main() safe {
  smoke_once();
  stampede_once();
  return 0;
}
