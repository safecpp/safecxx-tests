// What scoped threads, channels and once_lock reject: two threads with one
// mutable borrow, sharing a type that isn't sync, moving one that isn't
// send, a scope_each function that writes through what it shares, a shared
// receiver, and taking a once_lock's value while it is borrowed. A plain
// thread still can't borrow a local.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void two_mutable() safe {
  int a = 0;
  std2::thread::scope([r = ^mut a]() mutable safe { *r += 1; },
                      [r = ^mut a]() mutable safe { *r += 1; }); // expected-error {{cannot mutably borrow 'a' while it is mutably borrowed}}
}

// A cell can't be shared between threads.
void cell_shared() safe {
  std2::cell<int> c(0);
  std2::thread::scope([r = ^const c]() safe { r->set(1); }); // expected-error {{no matching function for call to 'scope'}}
}

// An rc can't be moved to another thread.
void rc_moved() safe {
  std2::rc<int> p(1);
  std2::thread::scope([q = rel p]() safe { }); // expected-error {{no matching function for call to 'scope'}}
}

void rc_items() safe {
  std2::vector<std2::rc<int>> v{};
  std2::thread::scope_each((rel v).into_iter(), [](std2::rc<int> x) safe { }); // expected-error {{no matching function for call to 'scope_each'}}
}

// scope_each's function is shared by every thread, so it is called through
// a shared borrow: it can't write through a mutable borrow it holds.
void each_writes() safe {
  std2::vector<int> v{1};
  int total = 0;
  std2::thread::scope_each(v.iter(), [t = ^mut total](const int^ x) safe { *t += *x; }); // expected-error {{cannot write to '*t': it is reached through a shared borrow}}
  std2::thread::scope_each(v.iter(), [t = ^mut total](const int^ x) mutable safe { *t += *x; }); // expected-error {{no matching function for call to 'scope_each'}}
}

// One receiver, which can't be shared.
void receiver_shared() safe {
  auto ch = std2::channel<int>();
  std2::receiver<int> rx = rel ch.1;
  std2::thread::scope([r = ^const rx]() safe { r.recv(); }); // expected-error {{no matching function for call to 'scope'}}
}

// A sender can be: two threads send through one.
void sender_shared() safe {
  auto ch = std2::channel<int>();
  std2::sender<int> tx = rel ch.0;
  std2::thread::scope([s = ^const tx]() safe { (void)s.send(1); }, [s = ^const tx]() safe { (void)s.send(2); });
}

void once_lock_not_sync() safe {
  std2::once_lock<std2::cell<int>> o{};
  std2::thread::scope([r = ^const o]() safe { }); // expected-error {{no matching function for call to 'scope'}}
}

void once_lock_take_while_borrowed() safe {
  std2::once_lock<int> o{};
  const int^ x = o.get_or_init([]() safe { return 1; });
  mut o.take(); // expected-error {{cannot mutably borrow 'o' while it is borrowed}}
  int y = *x;
}

void plain_thread_borrows_local() safe {
  int k = 0;
  std2::thread t([r = ^const k]() safe { });
} // expected-error {{'k' goes out of scope while it is still borrowed}}

// After a scope, its borrows have ended.
void after_scope() safe {
  std2::vector<int> v{1, 2};
  std2::thread::scope([s = v.slice()]() safe { });
  mut v.push_back(3);
}
