// Translated from rust-lang/rust library/std/tests/sync/condvar.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 11 of the file's 22 tests are translated, counting the
// nonpoison_and_poison_unwrap_test! smoke as one: smoke and the 10
// nonpoison_* tests. Condvar is std2::condition_variable, used through the
// mutex guard: c.wait(&mut g) is g.wait(c), and c.wait_timeout(&mut g, d)
// is g.wait_for(c, d), whose result is false where timed_out() is true.
// std2 has no wait_while or wait_timeout_while; they are the helpers
// wait_while and wait_timeout_while below, loops over wait and wait_for as
// the originals are in Rust's library. The Arc of a (Mutex, Condvar) tuple
// is an arc of the struct `pair`, the channels are a std2::latch, and each
// closure given to thread::spawn is a named function. Differences in what
// is translated:
//   - the timeouts of Duration::from_millis(u64::MAX) and
//     from_secs(u64::MAX.div_ceil(1_000_000_000)) are 100 years. With the
//     longest std2 duration, the largest signed 64-bit count of
//     nanoseconds, wait_for returns at once and reports a timeout: the
//     deadline it computes from the clock overflows (a std2 bug, reported,
//     and the failure timeout_nanoseconds exists to catch).
//   - timeout_nanoseconds: the other thread sleeps 200 milliseconds where
//     the original sleeps 2 seconds, and sets the value through a guard
//     where the original uses Mutex::set.
// Not translated:
//   - poisoning: the 10 poison_* tests, which differ from their nonpoison_*
//     twins only in unwrapping lock results, and test_arc_condvar_poison.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

namespace chrono = std2::chrono;

// Rust's unit type `()`.
struct unit_type { };

template<class T>
struct pair {
  std2::mutex<T> lock;
  std2::condition_variable cond;
  explicit pair(T value) safe : lock(rel value), cond() { }
};

chrono::duration longest() safe { return chrono::hours(24 * 365 * 100); }

void smoke() safe {
  std2::condition_variable c{};
  c.notify_one();
  c.notify_all();
}

void notify_one_thread(std2::arc<pair<unit_type>> p) safe {
  auto _g = p->lock.lock();
  p->cond.notify_one();
}

void notify_one() safe {
  std2::arc<pair<unit_type>> p(pair<unit_type>(unit_type{}));
  auto g = p->lock.lock();
  std2::thread _t(notify_one_thread, cpy p);
  mut g.wait(p->cond);
  drp g;
  _t rel.join();
}

const int N = 10;

struct all_data {
  std2::mutex<int> lock;
  std2::condition_variable cond;
  std2::latch full;
  std2::latch woken;
  all_data() safe : lock(0), cond(), full(1), woken(N) { }
};

void notify_all_thread(std2::arc<all_data> data) safe {
  {
    auto cnt = data->lock.lock();
    *mut cnt += 1;
    if (*cnt == N) data->full.count_down();
    while (*cnt != 0) mut cnt.wait(data->cond);
  }
  data->woken.count_down();
}

void notify_all() safe {
  std2::arc<all_data> data(all_data{});
  for (int i = 0; i < N; ++i) {
    std2::thread t(notify_all_thread, cpy data);
  }
  data->full.wait();
  {
    auto cnt = data->lock.lock();
    *mut cnt = 0;
    data->cond.notify_all();
  }
  data->woken.wait();
  // The threads are not joined in the original; wait for them to let go of
  // the shared state so that it is freed before the test ends.
  while (data.strong_count() != 1) std2::this_thread::yield();
}

struct packet {
  std2::mutex<bool> lock;
  std2::condition_variable cvar;
  std2::latch parent_locked;
  packet() safe : lock(false), cvar(), parent_locked(1) { }
};

void arc_condvar_child(std2::arc<packet> packet2) safe {
  // Wait until our parent has taken the lock.
  packet2->parent_locked.wait();

  // Set the data to `true` and wake up our parent.
  auto guard = packet2->lock.lock();
  *mut guard = true;
  packet2->cvar.notify_one();
}

void test_mutex_arc_condvar() safe {
  std2::arc<packet> p(packet{});
  std2::thread _t(arc_condvar_child, cpy p);
  {
    auto guard = p->lock.lock();
    // Wake up our child.
    p->parent_locked.count_down();

    // Wait until our child has set the data to `true`.
    CHECK(!*guard);
    while (!*guard) mut guard.wait(p->cvar);
  }
  _t rel.join();
}

void set_and_notify(std2::arc<pair<bool>> pair2) safe {
  auto started = pair2->lock.lock();
  *mut started = true;
  // We notify the condvar that the value has changed.
  pair2->cond.notify_one();
}

void wait_while() safe {
  std2::arc<pair<bool>> p(pair<bool>(false));

  // Inside of our lock, spawn a new thread, and then wait for it to start.
  std2::thread t(set_and_notify, cpy p);

  // Wait for the thread to start up.
  {
    auto guard = p->lock.lock();
    while (!*guard) mut guard.wait(p->cond);
    CHECK(*guard);
  }
  t rel.join();
}

void wait_timeout_wait() safe {
  pair<unit_type> p(unit_type{});

  for (;;) {
    auto g = p.lock.lock();
    bool no_timeout = mut g.wait_for(p.cond, chrono::milliseconds(1));
    // spurious wakeups mean this isn't necessarily true
    // so execute test again, if not timeout
    if (no_timeout) continue;

    break;
  }
}

// Condvar::wait_timeout_while for a condition that is always true: waits
// until the timeout is over, however often it wakes. True if it timed out.
bool wait_timeout_while_true(const pair<unit_type>^ p, chrono::duration dur) safe {
  auto g = p->lock.lock();
  auto start = chrono::steady_clock::now();
  for (;;) {
    auto elapsed = chrono::steady_clock::now() - start;
    if (!(elapsed < dur)) return true;
    mut g.wait_for(p->cond, dur - elapsed);
  }
}

void wait_timeout_while_wait() safe {
  pair<unit_type> p(unit_type{});
  bool timed_out = wait_timeout_while_true(^const p, chrono::milliseconds(1));
  // no spurious wakeups. ensure it timed-out
  CHECK(timed_out);
}

void wait_timeout_while_instant_satisfy() safe {
  pair<unit_type> p(unit_type{});

  auto g = p.lock.lock();
  // wait_timeout_while with the condition |_| false: the condition is
  // looked at before any waiting, so no wait is made and no time is needed.
  bool timed_out = false;
  bool condition = false;
  while (condition) timed_out = !mut g.wait_for(p.cond, chrono::milliseconds(0));
  // ensure it didn't time-out even if we were not given any time.
  CHECK(!timed_out);
}

void sleep_set_and_notify(std2::arc<pair<bool>> pair_copy) safe {
  auto started = pair_copy->lock.lock();
  std2::this_thread::sleep_for(chrono::milliseconds(1));
  *mut started = true;
  pair_copy->cond.notify_one();
}

void wait_timeout_while_wake() safe {
  std2::arc<pair<bool>> p(pair<bool>(false));
  auto g = p->lock.lock();
  std2::thread _t(sleep_set_and_notify, cpy p);

  bool timed_out = false;
  while (!*g) {
    if (!mut g.wait_for(p->cond, longest())) {
      timed_out = true;
      break;
    }
  }
  // ensure it didn't time-out even if we were not given any time.
  CHECK(!timed_out);
  CHECK(*g);
  drp g;
  _t rel.join();
}

struct wake_data {
  std2::mutex<unit_type> m;
  std2::condition_variable c;
  wake_data() safe : m(unit_type{}), c() { }
};

void wake_thread(std2::arc<wake_data> d, std2::arc<std2::atomic<bool>> notified_copy) safe {
  auto _g = d->m.lock();
  std2::this_thread::sleep_for(chrono::milliseconds(1));
  notified_copy->store(true, std::memory_order_relaxed);
  d->c.notify_one();
}

void wait_timeout_wake() safe {
  std2::arc<wake_data> d(wake_data{});

  for (;;) {
    std2::arc<std2::atomic<bool>> notified(std2::atomic<bool>(false));
    auto g = d->m.lock();
    std2::thread t(wake_thread, cpy d, cpy notified);

    bool timeout_res = mut g.wait_for(d->c, longest());
    CHECK(timeout_res);
    // spurious wakeups mean this isn't necessarily true
    // so execute test again, if not notified
    bool was_notified = notified->load(std::memory_order_relaxed);
    drp g;
    t rel.join();
    if (!was_notified) continue;

    break;
  }
}

void nanoseconds_sender(std2::arc<pair<bool>> p) safe {
  // Sleep so that the other thread has a chance to encounter the
  // timeout.
  std2::this_thread::sleep_for(chrono::milliseconds(200));
  {
    auto guard = p->lock.lock();
    *mut guard = true;
  }
  p->cond.notify_all();
}

// Some platforms internally cast the timeout duration into nanoseconds.
// If they fail to consider overflow during the conversion, `wait_timeout`
// will return immediately and indicate a timeout for durations that are
// very long.
void timeout_nanoseconds() safe {
  std2::arc<pair<bool>> p(pair<bool>(false));
  std2::thread t(nanoseconds_sender, cpy p);
  {
    auto guard = p->lock.lock();
    // Loop until `sent` is set by the thread to guard against spurious
    // wakeups.
    for (;;) {
      if (*guard) break;

      // If there is internal overflow, this call will return almost
      // immediately, before the other thread has reached the `notify_all`,
      // and indicate a timeout.
      bool res = mut guard.wait_for(p->cond, longest());
      CHECK(res);
    }
  }
  t rel.join();
}

int main() safe {
  smoke();
  notify_one();
  notify_all();
  test_mutex_arc_condvar();
  wait_while();
  wait_timeout_wait();
  wait_timeout_while_wait();
  wait_timeout_while_instant_satisfy();
  wait_timeout_while_wake();
  wait_timeout_wake();
  timeout_nanoseconds();
  return 0;
}
