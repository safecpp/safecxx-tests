// The lifetimes in atomic<T>, mutex<T> and shared_mutex<T> are invariant,
// because each can be written through a shared borrow: a function given a
// shared borrow of one holding a long borrow, and a shorter borrow, could
// otherwise store the shorter one for the caller to read later.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void store_atomic/(a)(const std2::atomic<const int^/a>^ at, const int^/a x) safe {
  at->store(x);
}

void atomic_shorter() safe {
  int long_lived = 1;
  std2::atomic<const int^> at(^long_lived);
  {
    int y = 2;
    store_atomic(^at, ^const y); // expected-note {{shared borrow of 'y' created here}}
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  int z = *at.load(); // expected-note {{borrow later used here, through 'at'}}
}

void store_mutex/(a)(const std2::mutex<const int^/a>^ m, const int^/a x) safe {
  auto g = m->lock();
  mut *g = x;
}

void mutex_shorter() safe {
  int long_lived = 1;
  std2::mutex<const int^> m(^long_lived);
  {
    int y = 2;
    store_mutex(^m, ^const y); // expected-note {{shared borrow of 'y' created here}}
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  auto g = m.lock(); // expected-note {{borrow later used here, through 'm'}}
  int z = **g;
}

void store_shared_mutex/(a)(const std2::shared_mutex<const int^/a>^ m, const int^/a x) safe {
  auto g = m->lock();
  mut *g = x;
}

void shared_mutex_shorter() safe {
  int long_lived = 1;
  std2::shared_mutex<const int^> m(^long_lived);
  {
    int y = 2;
    store_shared_mutex(^m, ^const y); // expected-note {{shared borrow of 'y' created here}}
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  auto g = m.lock_shared(); // expected-note {{borrow later used here, through 'm'}}
  int z = **g;
}
