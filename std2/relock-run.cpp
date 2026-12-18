// A thread that already holds a std2 lock and locks it again panics, where
// std::mutex and std::shared_mutex have undefined behaviour; a try_lock
// reports the lock as taken. Other threads are unaffected: two threads still
// hold a shared_mutex in shared mode together.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -lpthread -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t mutex 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t shared-shared 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t shared-exclusive 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t exclusive-shared 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t forgotten 2>&1 | FileCheck %s --check-prefix=HELD
// RUN: not --crash %t once 2>&1 | FileCheck %s --check-prefix=HELD
// HELD: lock is already held by the thread locking it

#include <cstring>

#feature on safety
#include <std2.h>

struct both {
  std2::shared_mutex<int> value;
  std2::latch reader_in;
  std2::latch release;
  both() safe : value(7), reader_in(1), release(1) { }
};

// Holds the mutex in shared mode until told to let go.
void reader(std2::arc<both> b) safe {
  auto guard = b->value.lock_shared();
  b->reader_in.count_down();
  b->release.wait();
}

struct again {
  std2::once_flag flag;
  again() safe : flag() { }
};

void nested(const again^ a) safe {
  std2::call_once(a->flag, []() safe { });
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe { bool m_mutex = !std::strcmp(mode, "mutex"); }
  unsafe { bool m_ss = !std::strcmp(mode, "shared-shared"); }
  unsafe { bool m_se = !std::strcmp(mode, "shared-exclusive"); }
  unsafe { bool m_es = !std::strcmp(mode, "exclusive-shared"); }
  unsafe { bool m_forgotten = !std::strcmp(mode, "forgotten"); }
  unsafe { bool m_once = !std::strcmp(mode, "once"); }

  std2::mutex<int> m(1);
  {
    auto held = m.lock();
    unsafe { printf("mutex try while held %d\n", m.try_lock().is_none()); }
    // CHECK: mutex try while held 1
    if (m_mutex) auto second = m.lock();
  }
  // Released by the guard, so both ways of locking work again, in turn.
  {
    auto again = m.try_lock();
    unsafe { printf("mutex try when free %d\n", again.is_some()); }
    // CHECK: mutex try when free 1
  }
  {
    auto again = m.lock();
    unsafe { printf("mutex lock when free %d\n", *again); }
    // CHECK: mutex lock when free 1
  }

  std2::shared_mutex<int> sm(2);
  {
    auto shared = sm.lock_shared();
    unsafe { printf("shared try while shared %d %d\n", sm.try_lock().is_none(), sm.try_lock_shared().is_none()); }
    // CHECK: shared try while shared 1 1
    if (m_ss) auto second = sm.lock_shared();
    if (m_se) auto second = sm.lock();
  }
  {
    auto exclusive = sm.lock();
    unsafe { printf("shared try while exclusive %d %d\n", sm.try_lock().is_none(), sm.try_lock_shared().is_none()); }
    // CHECK: shared try while exclusive 1 1
    if (m_es) auto second = sm.lock_shared();
  }
  {
    auto exclusive = sm.try_lock();
    unsafe { printf("shared free again %d\n", exclusive.is_some()); }
    // CHECK: shared free again 1
  }

  // Two threads hold the mutex in shared mode at once.
  {
    std2::arc<both> b(both{});
    std2::thread t(reader, cpy b);
    b->reader_in.wait();
    {
      auto mine = b->value.lock_shared();
      unsafe { printf("shared with another thread %d\n", *mine); }
      // CHECK: shared with another thread 7
    }
    // The other thread's guard is not this thread's: an exclusive try fails
    // because the lock is taken, not because of the record.
    unsafe { printf("exclusive while another reads %d\n", b->value.try_lock().is_none()); }
    // CHECK: exclusive while another reads 1
    b->release.count_down();
    t rel.join();
    unsafe { printf("exclusive after it left %d\n", b->value.try_lock().is_some()); }
    // CHECK: exclusive after it left 1
  }

  // A guard that is forgotten never unlocks; locking again panics instead
  // of waiting forever.
  if (m_forgotten) {
    std2::forget(m.lock());
    auto never = m.lock();
  }

  // call_once from inside the initialization it is running.
  {
    again a{};
    std2::call_once(a.flag, []() safe { });
    unsafe { printf("once %d\n", a.flag.done()); }
    // CHECK: once 1
  }
  if (m_once) {
    again a{};
    const again^ r = ^const a;
    std2::call_once(a.flag, [r]() safe { nested(r); });
  }
  return 0;
}
