// The guards of mutex and shared_mutex keep the mutex borrowed, and the
// data they hand out keeps the guard borrowed: data can't be used after its
// guard is gone or across a wait, and a mutex can't go while it is locked.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int read(const int^ p) safe { return *p; }

void data_after_unlock() safe {
  std2::mutex<int> m(1);
  auto guard = m.lock();
  const int^ p = guard.borrow(); // expected-note {{shared borrow of 'guard' created here}}
  drp guard; // expected-error {{cannot drop 'guard' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void data_from_deref_after_unlock() safe {
  std2::mutex<int> m(1);
  auto guard = m.lock();
  int^ p = *mut guard; // expected-note {{mutable borrow of 'guard' created here}}
  drp guard; // expected-error {{cannot drop 'guard' while it is mutably borrowed}}
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void data_held_across_wait(const std2::mutex<int>^ m, const std2::condition_variable^ cv) safe {
  auto guard = m.lock();
  int^ data = mut guard.borrow(); // expected-note {{mutable borrow of 'guard' created here}}
  mut guard.wait(cv); // expected-error {{cannot mutably borrow 'guard' while it is mutably borrowed}}
  *data = 1; // expected-note {{borrow later used here, through 'data'}}
}

void data_held_across_wait_for(const std2::mutex<int>^ m, const std2::condition_variable^ cv) safe {
  auto guard = m.lock();
  const int^ data = guard.borrow(); // expected-note {{shared borrow of 'guard' created here}}
  mut guard.wait_for(cv, std2::chrono::seconds(1)); // expected-error {{cannot mutably borrow 'guard' while it is borrowed}}
  read(data); // expected-note {{borrow later used here, through 'data'}}
}

void mutex_moved_while_locked() safe {
  std2::mutex<int> m(1);
  auto guard = m.lock(); // expected-note {{shared borrow of 'm' created here}}
  std2::mutex<int> moved = rel m; // expected-error {{cannot relocate 'm' while it is borrowed}}
  read(*guard); // expected-note {{borrow later used here, through 'guard'}}
}

void mutex_dropped_while_try_locked() safe {
  std2::mutex<int> m(1);
  auto guard = m.try_lock(); // expected-note {{shared borrow of 'm' created here}}
  drp m; // expected-error {{cannot drop 'm' while it is borrowed}}
  bool held = guard.is_some(); // expected-note {{borrow later used here, through 'guard'}}
}

void shared_data_after_unlock() safe {
  std2::shared_mutex<int> m(1);
  auto guard = m.lock_shared();
  const int^ p = *guard; // expected-note {{shared borrow of 'guard' created here}}
  drp guard; // expected-error {{cannot drop 'guard' while it is borrowed}}
  read(p); // expected-note {{borrow later used here, through 'p'}}
}

void exclusive_data_after_unlock() safe {
  std2::shared_mutex<int> m(1);
  auto guard = m.lock();
  int^ p = mut guard.borrow(); // expected-note {{mutable borrow of 'guard' created here}}
  drp guard; // expected-error {{cannot drop 'guard' while it is mutably borrowed}}
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void shared_mutex_moved_while_locked() safe {
  std2::shared_mutex<int> m(1);
  auto guard = m.lock_shared(); // expected-note {{shared borrow of 'm' created here}}
  std2::shared_mutex<int> moved = rel m; // expected-error {{cannot relocate 'm' while it is borrowed}}
  read(*guard); // expected-note {{borrow later used here, through 'guard'}}
}

void two_writers_through_one_guard() safe {
  std2::mutex<int> m(1);
  auto guard = m.lock();
  int^ p = mut guard.borrow(); // expected-note {{mutable borrow of 'guard' created here}}
  int^ q = mut guard.borrow(); // expected-error {{cannot mutably borrow 'guard' while it is mutably borrowed}}
  *p = 2; // expected-note {{borrow later used here, through 'p'}}
}

void fine(const std2::mutex<int>^ m, const std2::condition_variable^ cv) safe {
  auto guard = m.lock();
  while (*guard == 0) mut guard.wait(cv);
  int x = read(guard.borrow());
  *mut guard = x + 1;
  drp guard;
  std2::shared_mutex<int> sm(1);
  { auto r = sm.lock_shared(); x = *r; }
  std2::shared_mutex<int> moved = rel sm;
}
