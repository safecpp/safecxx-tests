// std2::arc and arc::weak shared between threads: the counts are exact after
// copies, drops, downgrades and upgrades on several threads at once; an
// upgrade racing the last drop either gets the value or none; the value is
// dropped once.
// REQUIRES: safecxx, tsan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=thread %s -lstdc++ -lpthread -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void churn(std2::arc<unit::counted> a) safe {
  for (int i = 0; i < 3000; ++i) {
    std2::arc<unit::counted> copy = cpy a;
    auto weak = copy.downgrade();
    auto weak2 = cpy weak;
    auto again = weak2.upgrade();
    if (again.is_none()) std2::panic("upgrade failed while an arc was alive");
    if ((*copy).value != 9) std2::panic("value changed");
  }
}

void counts_are_exact() safe {
  {
    std2::arc<unit::counted> a(unit::counted(9));
    std2::thread t1(churn, cpy a);
    std2::thread t2(churn, cpy a);
    std2::thread t3(churn, cpy a);
    churn(cpy a);
    t1 rel.join();
    t2 rel.join();
    t3 rel.join();
    CHECK_EQ(a.strong_count(), 1u);
    CHECK_EQ(a.weak_count(), 0u);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

struct tally {
  std2::atomic<int> hits;
  std2::latch started;
  tally() safe : hits(0), started(2) { }
};

// Upgrades until the value is gone; each success keeps it alive briefly.
void upgrader(std2::arc<unit::counted>::weak weak, std2::arc<tally> t) safe {
  t->started.count_down();
  for (;;) {
    auto got = weak.upgrade();
    if (got.is_none()) return;
    std2::arc<unit::counted> alive = (rel got).or_panic();
    if (alive->value != 5) std2::panic("value changed");
    t->hits.fetch_add(1);
  }
}

void upgrade_races_last_drop() safe {
  std2::arc<unit::counted> value(unit::counted(5));
  std2::arc<tally> t(tally{});
  std2::thread t1(upgrader, value.downgrade(), cpy t);
  std2::thread t2(upgrader, value.downgrade(), cpy t);
  t->started.wait();
  while (t->hits.load() < 50) std2::this_thread::yield();
  CHECK_EQ(value.weak_count(), 2u);
  drp value;
  t1 rel.join();
  t2 rel.join();
  CHECK(t->hits.load() >= 50);
  CHECK_EQ(unit::live(), 0);
}

void hold_weak(std2::arc<unit::counted>::weak weak, std2::arc<tally> t) safe {
  t->started.wait();
  if (weak.upgrade().is_some()) t->hits.fetch_add(1);
}

// Weak references on other threads outlive the value: it is dropped with
// the last arc, and the allocation goes with the last weak reference.
void weak_outlives_value() safe {
  std2::arc<tally> t(tally{});
  std2::arc<unit::counted> value(unit::counted(1));
  std2::thread t1(hold_weak, value.downgrade(), cpy t);
  std2::thread t2(hold_weak, value.downgrade(), cpy t);
  drp value;
  CHECK_EQ(unit::live(), 0);
  t->started.count_down(2);
  t1 rel.join();
  t2 rel.join();
  CHECK_EQ(t->hits.load(), 0);
}

void last_drop_elsewhere(std2::arc<unit::counted> a, std2::arc<tally> t) safe {
  t->started.wait();
  t->hits.store(a->value);
}

// The last arc can be dropped by any thread.
void dropped_on_another_thread() safe {
  std2::arc<tally> t(tally{});
  std2::arc<unit::counted> value(unit::counted(3));
  std2::thread other(last_drop_elsewhere, cpy value, cpy t);
  drp value;
  CHECK_EQ(unit::live(), 1);
  t->started.count_down(2);
  other rel.join();
  CHECK_EQ(t->hits.load(), 3);
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  counts_are_exact();
  upgrade_races_last_drop();
  weak_outlives_value();
  dropped_on_another_thread();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
