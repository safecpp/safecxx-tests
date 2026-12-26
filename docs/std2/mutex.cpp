// The examples of spec/std2-guide/mutex.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: mutex
void mutex_construct() safe {
  mutex<vector<int>> list;  // holds an empty vector
  mutex<int> n(5);
  assert((*list.lock()).empty());
  assert(*n.lock() == 5);
}

// example: mutex::lock
void mutex_lock() safe {
  mutex<int> total(0);
  auto add = [t = ^const total]() safe {
    for (int i = 0; i < 100; ++i) {
      auto guard = t->lock();
      *mut guard += 1;
    }  // 'guard' is dropped here, which unlocks
  };
  thread::scope(cpy add, cpy add);
  assert(*total.lock() == 200);
}

// example: mutex::try_lock
void mutex_try_lock() safe {
  mutex<int> m(1);
  {
    auto guard = m.lock();
    assert(m.try_lock().is_none());
  }
  auto guard = m.try_lock().or_panic();
  assert(*guard == 1);
}

// example: mutex::lock_guard::operator*
void guard_deref() safe {
  mutex<int> m(1);
  auto guard = m.lock();
  *mut guard = 2;
  assert(*guard == 2);
}

// example: mutex::lock_guard::borrow
void guard_borrow() safe {
  mutex<string> m(string("a"));
  auto guard = m.lock();
  mut guard.borrow().append("b");
  assert(guard.borrow().size() == 2);
}

// example: mutex::lock_guard::wait
void guard_wait() safe {
  mutex<int> parcels(0);
  condition_variable arrived;
  thread::scope(
    [p = ^const parcels, a = ^const arrived]() safe {
      auto guard = p->lock();
      while (*guard == 0)
        mut guard.wait(*a);
      *mut guard -= 1;
    },
    [p = ^const parcels, a = ^const arrived]() safe {
      {
        auto guard = p->lock();
        *mut guard += 1;
      }
      a->notify_one();
    });
  assert(*parcels.lock() == 0);
}

// example: mutex::lock_guard::wait_for
void guard_wait_for() safe {
  mutex<bool> ready(false);
  condition_variable changed;
  auto deadline = chrono::steady_clock::now() + chrono::milliseconds(2);
  auto guard = ready.lock();
  while (!*guard && chrono::steady_clock::now() < deadline)
    mut guard.wait_for(changed, deadline - chrono::steady_clock::now());
  assert(!*guard);  // nobody set it, so the time ran out
}

// example: shared_mutex
void shared_mutex_construct() safe {
  shared_mutex<string> empty;
  shared_mutex<int> n(5);
  assert((*empty.lock_shared()).empty());
  assert(*n.lock_shared() == 5);
}

// example: shared_mutex::lock
void shared_mutex_lock() safe {
  shared_mutex<int> m(1);
  {
    auto guard = m.lock();
    *mut guard = 2;
  }
  assert(*m.lock_shared() == 2);
}

// example: shared_mutex::lock_shared
void shared_mutex_lock_shared() safe {
  shared_mutex<int> m(7);
  barrier both(2);
  auto reader = [m = ^const m, b = ^const both]() safe {
    auto guard = m->lock_shared();
    b->wait();  // goes on only when both threads hold a guard
    assert(*guard == 7);
  };
  thread::scope(cpy reader, cpy reader);
}

// example: shared_mutex::try_lock
void shared_mutex_try_lock() safe {
  shared_mutex<int> m(1);
  {
    auto reader = m.lock_shared();
    assert(m.try_lock().is_none());
  }
  assert(m.try_lock().is_some());
}

// example: shared_mutex::try_lock_shared
void shared_mutex_try_lock_shared() safe {
  shared_mutex<int> m(1);
  {
    auto writer = m.lock();
    assert(m.try_lock_shared().is_none());
  }
  assert(*m.try_lock_shared().or_panic() == 1);
}

// example: shared_mutex::lock_guard::operator*
void exclusive_guard_deref() safe {
  shared_mutex<int> m(1);
  auto guard = m.lock();
  *mut guard += 1;
  assert(*guard == 2);
}

// example: shared_mutex::lock_guard::borrow
void exclusive_guard_borrow() safe {
  shared_mutex<vector<int>> m;
  auto guard = m.lock();
  mut guard.borrow().push_back(1);
  assert(guard.borrow().size() == 1);
}

// example: shared_mutex::shared_lock_guard::operator*
void shared_guard_deref() safe {
  shared_mutex<int> m(5);
  auto guard = m.lock_shared();
  assert(*guard == 5);
}

// example: shared_mutex::shared_lock_guard::borrow
void shared_guard_borrow() safe {
  shared_mutex<string> m(string("text"));
  auto guard = m.lock_shared();
  assert(guard.borrow().size() == 4);
}

// example: condition_variable
void condition_variable_construct() safe {
  mutex<bool> ready(false);
  condition_variable changed;
  thread::scope(
    [r = ^const ready, c = ^const changed]() safe {
      auto guard = r->lock();
      while (!*guard)
        mut guard.wait(*c);
    },
    [r = ^const ready, c = ^const changed]() safe {
      {
        auto guard = r->lock();
        *mut guard = true;
      }
      c->notify_one();
    });
  assert(*ready.lock());
}

// example: condition_variable::notify_one
void condition_variable_notify_one() safe {
  mutex<vector<int>> jobs;
  condition_variable added;
  thread::scope(
    [j = ^const jobs, a = ^const added]() safe {
      auto guard = j->lock();
      while ((*guard).empty())
        mut guard.wait(*a);
      assert((mut guard.borrow().pop_back()).or_panic() == 7);
    },
    [j = ^const jobs, a = ^const added]() safe {
      {
        auto guard = j->lock();
        mut guard.borrow().push_back(7);
      }
      a->notify_one();  // one job, so one thread is enough
    });
  assert((*jobs.lock()).empty());
}

// example: condition_variable::notify_all
void condition_variable_notify_all() safe {
  mutex<bool> open(false);
  condition_variable opened;
  atomic<int> through(0);
  auto visitor = [o = ^const open, c = ^const opened, t = ^const through]() safe {
    auto guard = o->lock();
    while (!*guard)
      mut guard.wait(*c);
    ++*t;
  };
  thread::scope(cpy visitor, cpy visitor,
    [o = ^const open, c = ^const opened]() safe {
      {
        auto guard = o->lock();
        *mut guard = true;
      }
      c->notify_all();
    });
  assert(through.load() == 2);
}
// end

int main() {
  mutex_construct(); mutex_lock(); mutex_try_lock(); guard_deref();
  guard_borrow(); guard_wait(); guard_wait_for(); shared_mutex_construct();
  shared_mutex_lock(); shared_mutex_lock_shared(); shared_mutex_try_lock();
  shared_mutex_try_lock_shared(); exclusive_guard_deref();
  exclusive_guard_borrow(); shared_guard_deref(); shared_guard_borrow();
  condition_variable_construct(); condition_variable_notify_one();
  condition_variable_notify_all();
}
