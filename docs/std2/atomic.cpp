// The examples of spec/std2-guide/atomic.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: atomic
void atomic_construct() safe {
  atomic<int> zero;
  atomic<int> n(5);
  assert(zero.load() == 0 && n.load() == 5);
}

// example: atomic::load
void atomic_load() safe {
  atomic<int> n(5);
  assert(n.load() == 5);
  assert(n.load(std::memory_order_relaxed) == 5);
}

// example: atomic::store
void atomic_store() safe {
  const atomic<int> n(1);
  n.store(2);  // 'n' is const, and other threads may be using it
  assert(n.load() == 2);
}

// example: atomic::exchange
void atomic_exchange() safe {
  atomic<int> n(1);
  int old = n.exchange(2);
  assert(old == 1 && n.load() == 2);
}

// example: atomic::compare_exchange_strong
void atomic_compare_exchange_strong() safe {
  atomic<int> n(5);
  int expected = 4;
  assert(!n.compare_exchange_strong(^expected, 9));
  assert(expected == 5);  // the value that was found
  assert(n.compare_exchange_strong(^expected, 9));
  assert(n.load() == 9);
}

// example: atomic::compare_exchange_weak
void atomic_compare_exchange_weak() safe {
  atomic<int> n(5);
  int seen = n.load();
  int doubled = seen * 2;
  while (!n.compare_exchange_weak(^seen, doubled))
    doubled = seen * 2;  // 'seen' is now the current value: try again with it
  assert(n.load() == 10);
}

// example: atomic::fetch_add
void atomic_fetch_add() safe {
  atomic<int> total(0);
  thread::scope_each(views::iota(1, 5), [t = ^const total](int i) safe { t->fetch_add(i); });
  assert(total.load() == 10);
  assert(total.fetch_add(1) == 10);  // the value before
}

// example: atomic::fetch_sub
void atomic_fetch_sub() safe {
  atomic<int> n(10);
  assert(n.fetch_sub(3) == 10);
  assert(n.load() == 7);
}

// example: atomic::fetch_and
void atomic_fetch_and() safe {
  atomic<unsigned> bits(0b1101);
  assert(bits.fetch_and(0b0111) == 0b1101);
  assert(bits.load() == 0b0101);
}

// example: atomic::fetch_or
void atomic_fetch_or() safe {
  atomic<unsigned> bits(0b0001);
  assert(bits.fetch_or(0b0100) == 0b0001);
  assert(bits.load() == 0b0101);
}

// example: atomic::fetch_xor
void atomic_fetch_xor() safe {
  atomic<unsigned> bits(0b0011);
  assert(bits.fetch_xor(0b0110) == 0b0011);
  assert(bits.load() == 0b0101);
}

// example: atomic::fetch_max
void atomic_fetch_max() safe {
  atomic<int> highest(5);
  highest.fetch_max(3);
  assert(highest.load() == 5);
  highest.fetch_max(8);
  assert(highest.load() == 8);
}

// example: atomic::fetch_min
void atomic_fetch_min() safe {
  atomic<int> lowest(5);
  assert(lowest.fetch_min(3) == 5);
  assert(lowest.load() == 3);
}

// example: atomic::add_fetch
void atomic_add_fetch() safe {
  atomic<int> n(10);
  assert(n.add_fetch(5) == 15);  // the value after
  atomic<double> sum(0.5);
  assert(sum.add_fetch(1.0) == 1.5);
}

// example: atomic::sub_fetch
void atomic_sub_fetch() safe {
  atomic<int> n(10);
  assert(n.sub_fetch(3) == 7);
}

// example: atomic::operator++
void atomic_increment() safe {
  atomic<int> n(0);
  assert(++n == 1);
  assert(n++ == 1);
  assert(n.load() == 2);
}

// example: atomic::operator--
void atomic_decrement() safe {
  atomic<int> n(2);
  assert(--n == 1);
  assert(n-- == 1);
  assert(n.load() == 0);
}

// example: atomic::wait
void atomic_wait() safe {
  atomic<int> answer(0);
  thread::scope(
    [a = ^const answer]() safe {
      a->wait(0);  // until the value isn't 0
      assert(a->load() == 42);
    },
    [a = ^const answer]() safe {
      a->store(42);
      a->notify_one();
    });
}

// example: atomic::notify_one
void atomic_notify_one() safe {
  atomic<bool> ready(false);
  thread::scope(
    [r = ^const ready]() safe { r->wait(false); },
    [r = ^const ready]() safe { r->store(true); r->notify_one(); });
  assert(ready.load());
}

// example: atomic::notify_all
void atomic_notify_all() safe {
  atomic<bool> open(false);
  atomic<int> through(0);
  auto visitor = [o = ^const open, t = ^const through]() safe {
    o->wait(false);
    ++*t;
  };
  thread::scope(cpy visitor, cpy visitor,
    [o = ^const open]() safe { o->store(true); o->notify_all(); });
  assert(through.load() == 2);
}

// example: atomic_flag
void flag_construct() safe {
  atomic_flag stop;
  assert(!stop.test());
}

// example: atomic_flag::test_and_set
void flag_test_and_set() safe {
  atomic_flag claimed;
  assert(!claimed.test_and_set());  // the first to ask
  assert(claimed.test_and_set());   // it was set already
}

// example: atomic_flag::clear
void flag_clear() safe {
  atomic_flag f;
  f.test_and_set();
  f.clear();
  assert(!f.test());
}

// example: atomic_flag::test
void flag_test() safe {
  atomic_flag f;
  assert(!f.test());
  f.test_and_set();
  assert(f.test());
}
// end

int main() {
  atomic_construct(); atomic_load(); atomic_store(); atomic_exchange();
  atomic_compare_exchange_strong(); atomic_compare_exchange_weak();
  atomic_fetch_add(); atomic_fetch_sub(); atomic_fetch_and(); atomic_fetch_or();
  atomic_fetch_xor(); atomic_fetch_max(); atomic_fetch_min(); atomic_add_fetch();
  atomic_sub_fetch(); atomic_increment(); atomic_decrement(); atomic_wait();
  atomic_notify_one(); atomic_notify_all(); flag_construct();
  flag_test_and_set(); flag_clear(); flag_test();
}
