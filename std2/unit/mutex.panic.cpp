// The panics of std2's locks: a thread locking a mutex or shared_mutex it
// already holds, in each mode; a condition variable used with a second
// mutex; call_once entered again from its own initialization; a latch
// counted below zero.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -lpthread -o %t
// RUN: not --crash %t mutex 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t mutex-after-try 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t exclusive-exclusive 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t exclusive-shared 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t shared-exclusive 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t shared-shared 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t forgotten 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t once 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t two-mutexes 2>&1 | FileCheck %s --check-prefix=TWO
// RUN: not --crash %t two-mutexes-wait 2>&1 | FileCheck %s --check-prefix=TWO
// RUN: not --crash %t latch 2>&1 | FileCheck %s --check-prefix=LATCH
// RUN: not --crash %t latch-many 2>&1 | FileCheck %s --check-prefix=LATCH
// RUN: %t none
// HELD: lock is already held by the thread locking it
// TWO: condition_variable used with two mutexes
// LATCH: latch counted down below zero

#include <cstring>

#feature on safety
#include <std2.h>

namespace chrono = std2::chrono;

struct flag_holder {
  std2::once_flag flag;
  flag_holder() safe : flag() { }
};

void nested(const flag_holder^ h) safe {
  std2::call_once(h->flag, []() safe { });
}

bool is(const char* mode, const char* name) {
  return std::strcmp(mode, name) == 0;
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe { bool m_mutex = is(mode, "mutex"); }
  unsafe { bool m_after_try = is(mode, "mutex-after-try"); }
  unsafe { bool m_ee = is(mode, "exclusive-exclusive"); }
  unsafe { bool m_es = is(mode, "exclusive-shared"); }
  unsafe { bool m_se = is(mode, "shared-exclusive"); }
  unsafe { bool m_ss = is(mode, "shared-shared"); }
  unsafe { bool m_forgotten = is(mode, "forgotten"); }
  unsafe { bool m_once = is(mode, "once"); }
  unsafe { bool m_two = is(mode, "two-mutexes"); }
  unsafe { bool m_two_wait = is(mode, "two-mutexes-wait"); }
  unsafe { bool m_latch = is(mode, "latch"); }
  unsafe { bool m_latch_many = is(mode, "latch-many"); }

  std2::mutex<int> m(0);
  if (m_mutex) {
    auto first = m.lock();
    auto second = m.lock();
  }
  if (m_after_try) {
    auto first = m.try_lock();
    auto second = m.lock();
  }
  if (m_forgotten) {
    std2::forget(m.lock());
    auto never = m.lock();
  }

  std2::shared_mutex<int> sm(0);
  if (m_ee) {
    auto first = sm.lock();
    auto second = sm.lock();
  }
  if (m_es) {
    auto first = sm.lock();
    auto second = sm.lock_shared();
  }
  if (m_se) {
    auto first = sm.lock_shared();
    auto second = sm.lock();
  }
  if (m_ss) {
    auto first = sm.try_lock_shared();
    auto second = sm.lock_shared();
  }

  if (m_once) {
    flag_holder h{};
    const flag_holder^ r = ^const h;
    std2::call_once(h.flag, [r]() safe { nested(r); });
  }

  // One condition variable belongs to the first mutex it waits with.
  std2::condition_variable cv{};
  std2::mutex<int> other(0);
  {
    auto guard = m.lock();
    mut guard.wait_for(cv, chrono::milliseconds(1));
    // The same mutex again is fine.
    mut guard.wait_for(cv, chrono::milliseconds(1));
  }
  if (m_two) {
    auto guard = other.lock();
    mut guard.wait_for(cv, chrono::milliseconds(1));
  }
  if (m_two_wait) {
    auto guard = other.lock();
    mut guard.wait(cv);
  }

  std2::latch l(2);
  l.count_down();
  if (m_latch_many) l.count_down(2);
  l.count_down();
  if (m_latch) l.count_down();
  return 0;
}
