// The examples of spec/std2-guide/synchronization.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: once_flag
void once_flag_construct() safe {
  once_flag started;
  assert(!started.done());
}

// example: once_flag::done
void once_flag_done() safe {
  once_flag flag;
  call_once(flag, []() safe { });
  assert(flag.done());
}

// example: call_once
void call_once_example() safe {
  once_flag flag;
  atomic<int> calls(0);
  auto work = [f = ^const flag, c = ^const calls]() safe {
    call_once(*f, [c]() safe { ++*c; });
    assert(c->load() == 1);  // done, whichever thread did it
  };
  thread::scope(cpy work, cpy work, cpy work);
  assert(calls.load() == 1);
}

// example: once_lock
void once_lock_construct() safe {
  once_lock<string> name;
  assert(name.get().is_none());
}

// example: once_lock::get
void once_lock_get() safe {
  once_lock<int> port;
  assert(port.get().is_none());
  port.set(8080).or_panic();
  assert(*port.get().or_panic() == 8080);
}

// example: once_lock::set
void once_lock_set() safe {
  once_lock<int> port;
  assert(port.set(8080).is_ok());
  assert(port.set(9090).err_or_panic() == 9090);  // it stays 8080
  assert(*port.get().or_panic() == 8080);
}

// example: once_lock::get_or_init
void once_lock_get_or_init() safe {
  once_lock<string> greeting;
  const string^ a = greeting.get_or_init([]() safe { return string("hello"); });
  const string^ b = greeting.get_or_init([]() safe { return string("unused"); });
  assert(*a == "hello" && *b == "hello");
}

// example: once_lock::get_mut
void once_lock_get_mut() safe {
  once_lock<int> n;
  assert((mut n.get_mut()).is_none());
  n.set(1).or_panic();
  *mut n.get_mut().or_panic() += 1;
  assert(*n.get().or_panic() == 2);
}

// example: once_lock::take
void once_lock_take() safe {
  once_lock<int> n;
  n.set(5).or_panic();
  assert((mut n.take()).or_panic() == 5);
  assert(n.get().is_none());
  assert(n.set(6).is_ok());  // it can be set again
}

// example: lazy_lock setup
const lazy_lock<vector<int>> squares([]() safe {
  vector<int> v;
  for (int i : views::iota(0, 10))
    mut v.push_back(i * i);
  return rel v;
});

// example: lazy_lock
void lazy_lock_construct() safe {
  assert((*squares).size() == 10);
  assert((*squares)[3] == 9);
}

// example: lazy_lock::get
void lazy_lock_get() safe {
  atomic<int> calls(0);
  lazy_lock answer([c = ^const calls]() safe { ++*c; return 42; });
  assert(calls.load() == 0);  // nothing is computed yet
  assert(*answer.get() == 42);
  assert(*answer.get() == 42);
  assert(calls.load() == 1);
}

// example: lazy_lock::operator*
void lazy_lock_deref() safe {
  lazy_lock name([]() safe { return string("Ada"); });
  assert(*name == "Ada");
}

// example: latch
void latch_construct() safe {
  latch ready(3);
  assert(!ready.try_wait());
  latch open(0);
  open.wait();  // returns at once
}

// example: latch::count_down
void latch_count_down() safe {
  latch l(3);
  l.count_down();
  l.count_down(2);
  assert(l.try_wait());
}

// example: latch::try_wait
void latch_try_wait() safe {
  latch l(1);
  assert(!l.try_wait());
  l.count_down();
  assert(l.try_wait());
}

// example: latch::wait
void latch_wait() safe {
  latch prepared(2);
  atomic<int> parts(0);
  auto worker = [l = ^const prepared, p = ^const parts]() safe {
    ++*p;
    l->count_down();
  };
  thread::scope(cpy worker, cpy worker, [l = ^const prepared, p = ^const parts]() safe {
    l->wait();
    assert(p->load() == 2);
  });
}

// example: barrier
void barrier_construct() safe {
  barrier alone(1);
  assert(alone.wait());  // nobody else to wait for
}

// example: barrier::wait
void barrier_wait() safe {
  barrier all(3);
  atomic<int> finished(0);
  atomic<int> leaders(0);
  auto worker = [b = ^const all, f = ^const finished, l = ^const leaders]() safe {
    ++*f;                        // the first step
    if (b->wait()) ++*l;
    assert(f->load() == 3);      // every thread has done the first step
  };
  thread::scope(cpy worker, cpy worker, cpy worker);
  assert(leaders.load() == 1);
}

// example: semaphore
void semaphore_construct() safe {
  semaphore slots(2);
  assert(slots.try_acquire() && slots.try_acquire());
  assert(!slots.try_acquire());
}

// example: semaphore::acquire
void semaphore_acquire() safe {
  semaphore slots(2);
  atomic<int> inside(0);
  thread::scope_each(views::iota(0, 6), [s = ^const slots, n = ^const inside](int) safe {
    s->acquire();
    assert(++*n <= 2);  // never more than two at once
    --*n;
    s->release();
  });
}

// example: semaphore::try_acquire
void semaphore_try_acquire() safe {
  semaphore s(1);
  assert(s.try_acquire());
  assert(!s.try_acquire());
}

// example: semaphore::try_acquire_for
void semaphore_try_acquire_for() safe {
  semaphore s(1);
  assert(s.try_acquire_for(chrono::milliseconds(1)));
  assert(!s.try_acquire_for(chrono::milliseconds(1)));
}

// example: semaphore::release
void semaphore_release() safe {
  semaphore s(0);
  s.release(2);
  assert(s.try_acquire() && s.try_acquire());
  s.release();
  assert(s.try_acquire());
}

// example: local_key setup
thread_local const local_key<cell<int>> calls([]() safe { return cell<int>(0); });

// example: local_key
void local_key_construct() safe {
  assert(calls.with([](const cell<int>^ c) safe { return c->get(); }) == 0);
}

// example: local_key::with setup
int count_call() safe {
  return calls.with([](const cell<int>^ c) safe {
    c->set(c->get() + 1);
    return c->get();
  });
}

// example: local_key::with
void local_key_with() safe {
  assert(count_call() == 1);
  assert(count_call() == 2);
  int other = thread::spawn(count_call).join();
  assert(other == 1);  // the other thread has a count of its own
}
// end

int main() {
  once_flag_construct(); once_flag_done(); call_once_example();
  once_lock_construct(); once_lock_get(); once_lock_set(); once_lock_get_or_init();
  once_lock_get_mut(); once_lock_take(); lazy_lock_construct(); lazy_lock_get();
  lazy_lock_deref(); latch_construct(); latch_count_down(); latch_try_wait();
  latch_wait(); barrier_construct(); barrier_wait(); semaphore_construct();
  semaphore_acquire(); semaphore_try_acquire(); semaphore_try_acquire_for();
  semaphore_release(); local_key_construct(); local_key_with();
}
