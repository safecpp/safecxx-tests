// ThreadSanitizer on std2's concurrency: reference counts of arc and its
// weak references changed from several threads, an upgrade racing the last
// drop, a counter under a mutex, values handed between threads with a
// condition variable, atomics, a shared_mutex with readers and a writer
// (blocking and try_lock), call_once, a latch, and an atomic_flag spin lock. All of it runs clean, and the data race that unsafe code can
// still write is reported.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t | FileCheck %s
// RUN: not %t race 2>&1 | FileCheck %s --check-prefix=RACE

#include <thread>

// Ordinary C++: two threads write one int with nothing to order them.
static int racy() {
  int shared_value = 0;
  std::thread a([&] { for (int i = 0; i < 1000; ++i) ++shared_value; });
  std::thread b([&] { for (int i = 0; i < 1000; ++i) ++shared_value; });
  a.join();
  b.join();
  return shared_value;
}

#feature on safety
#include <std2.h>

// Copies, weak references and upgrades of one arc from every thread.
void churn(std2::arc<int> a) safe {
  for (int i = 0; i < 5000; ++i) {
    std2::arc<int> copy = cpy a;
    auto weak = copy.downgrade();
    auto again = weak.upgrade();
    if (again.is_none()) std2::panic("upgrade failed while an arc was alive");
  }
}

// Upgrades until the value is gone; each success keeps it alive briefly.
void upgrader(std2::arc<std2::string>::weak weak, std2::arc<std2::atomic<int>> hits) safe {
  for (;;) {
    auto got = weak.upgrade();
    if (got.is_none()) return;
    std2::arc<std2::string> alive = (rel got).or_panic();
    if (alive->size() != 5) std2::panic("value changed");
    hits->fetch_add(1);
  }
}

void count(std2::arc<std2::mutex<int>> m, std2::arc<std2::atomic<int>> a) safe {
  for (int i = 0; i < 5000; ++i) {
    auto guard = m->lock();
    *mut guard += 1;
    a->fetch_add(1, std::memory_order_relaxed);
    int seen = a->load();
    int same = seen;
    while (!a->compare_exchange_weak(^seen, same)) same = seen;
  }
}

// What the producer has sent and the consumer has not yet taken. (A
// std2::deque can't be used here: std2's containers aren't send.)
struct pending {
  long sum;
  int count;
};

struct channel {
  std2::mutex<pending> items;
  std2::condition_variable ready;
  channel() safe : items(pending{0, 0}), ready() { }
};

void produce(std2::arc<channel> c) safe {
  for (int i = 1; i <= 2000; ++i) {
    {
      auto guard = c->items.lock();
      mut guard.borrow().sum += i;
      mut guard.borrow().count += 1;
    }
    c->ready.notify_one();
  }
}

struct both {
  int first;
  int second;
};

void read_many(std2::arc<std2::shared_mutex<both>> v, std2::arc<std2::atomic<int>> bad) safe {
  for (int i = 0; i < 2000; ++i) {
    auto guard = v->lock_shared();
    // The writer keeps the two members equal, so a reader that sees them
    // differ saw a write in progress.
    if (guard.borrow().first != guard.borrow().second) bad->fetch_add(1);
  }
}

void write_many(std2::arc<std2::shared_mutex<both>> v) safe {
  for (int i = 0; i < 2000; ++i) {
    auto guard = v->lock();
    mut guard.borrow().first = i;
    mut guard.borrow().second = i;
  }
}

struct gate {
  std2::once_flag once;
  std2::atomic<int> runs;
  std2::latch started;
  std2::atomic_flag busy;
  std2::atomic<int> inside;
  gate() safe : once(), runs(0), started(3), busy(), inside(0) { }
};

// One initialization between the threads, then a spin lock made of an
// atomic_flag: no two threads are inside it together.
void enter(std2::arc<gate> g) safe {
  const std2::atomic<int>^ runs = ^g->runs;
  std2::call_once(g->once, [runs]() safe { runs.fetch_add(1); });
  g->started.count_down();
  for (int i = 0; i < 2000; ++i) {
    while (g->busy.test_and_set()) std2::this_thread::yield();
    if (g->inside.fetch_add(1) != 0) std2::panic("two threads inside the spin lock");
    g->inside.fetch_sub(1);
    g->busy.clear();
  }
}

void try_read(std2::arc<std2::shared_mutex<both>> v, std2::arc<std2::atomic<int>> bad) safe {
  for (int i = 0; i < 2000; ++i) {
    auto guard = v->try_lock_shared();
    if (guard.is_none()) continue;
    auto held = (rel guard).or_panic();
    if (held.borrow().first != held.borrow().second) bad->fetch_add(1);
  }
}

void try_write(std2::arc<std2::shared_mutex<both>> v) safe {
  for (int i = 0; i < 2000; ++i) {
    auto guard = v->try_lock();
    if (guard.is_none()) continue;
    auto held = (rel guard).or_panic();
    mut held.borrow().first = i;
    mut held.borrow().second = i;
  }
}

int main(int argc, char** argv) safe {
  if (argc > 1) {
    // RACE: WARNING: ThreadSanitizer: data race
    unsafe { return racy() == 0; }
  }

  {
    std2::arc<int> a(7);
    std2::thread t1(churn, cpy a);
    std2::thread t2(churn, cpy a);
    std2::thread t3(churn, cpy a);
    churn(cpy a);
    t1 rel.join();
    t2 rel.join();
    t3 rel.join();
    unsafe { printf("arc %d %zu %zu\n", *a, a.strong_count(), a.weak_count()); }
    // CHECK: arc 7 1 0
  }

  {
    std2::arc<std2::string> value(std2::string("alive"));
    std2::arc<std2::atomic<int>> hits(std2::atomic<int>(0));
    std2::thread t1(upgrader, value.downgrade(), cpy hits);
    std2::thread t2(upgrader, value.downgrade(), cpy hits);
    while (hits->load() < 100) std2::this_thread::yield();
    drp value;
    t1 rel.join();
    t2 rel.join();
    unsafe { printf("upgrades stopped %d\n", hits->load() >= 100); }
    // CHECK: upgrades stopped 1
  }

  {
    std2::arc<std2::mutex<int>> m(std2::mutex<int>(0));
    std2::arc<std2::atomic<int>> a(std2::atomic<int>(0));
    std2::thread t1(count, cpy m, cpy a);
    std2::thread t2(count, cpy m, cpy a);
    std2::thread t3(count, cpy m, cpy a);
    t1 rel.join();
    t2 rel.join();
    t3 rel.join();
    auto guard = m->lock();
    unsafe { printf("counted %d %d\n", *guard, a->load()); }
    // CHECK: counted 15000 15000
  }

  {
    std2::arc<channel> c(channel{});
    std2::thread producer(produce, cpy c);
    long sum = 0;
    int received = 0;
    while (received < 2000) {
      auto guard = c->items.lock();
      while (guard.borrow().count == 0) mut guard.wait(c->ready);
      sum += guard.borrow().sum;
      received += guard.borrow().count;
      *mut guard = pending{0, 0};
    }
    producer rel.join();
    unsafe { printf("received %d %ld\n", received, sum); }
    // CHECK: received 2000 2001000
  }

  {
    std2::arc<std2::shared_mutex<both>> v(std2::shared_mutex<both>(both{0, 0}));
    std2::arc<std2::atomic<int>> bad(std2::atomic<int>(0));
    std2::thread r1(read_many, cpy v, cpy bad);
    std2::thread r2(read_many, cpy v, cpy bad);
    std2::thread w(write_many, cpy v);
    r1 rel.join();
    r2 rel.join();
    w rel.join();
    unsafe { printf("torn reads %d\n", bad->load()); }
    // CHECK: torn reads 0
  }

  {
    std2::arc<gate> g(gate{});
    std2::thread t1(enter, cpy g);
    std2::thread t2(enter, cpy g);
    std2::thread t3(enter, cpy g);
    g->started.wait();
    unsafe { printf("once %d %d\n", g->runs.load(), g->once.done()); }
    // CHECK: once 1 1
    t1 rel.join();
    t2 rel.join();
    t3 rel.join();
    unsafe { printf("spin lock free %d\n", !g->busy.test()); }
    // CHECK: spin lock free 1
  }

  {
    std2::arc<std2::shared_mutex<both>> v(std2::shared_mutex<both>(both{0, 0}));
    std2::arc<std2::atomic<int>> bad(std2::atomic<int>(0));
    std2::thread r1(try_read, cpy v, cpy bad);
    std2::thread r2(try_read, cpy v, cpy bad);
    std2::thread w(try_write, cpy v);
    r1 rel.join();
    r2 rel.join();
    w rel.join();
    unsafe { printf("torn try reads %d\n", bad->load()); }
    // CHECK: torn try reads 0
  }
  return 0;
}
