// An exclusive guard must not be copyable: two copies of a ref_cell's
// ref_mut or of a mutex's lock_guard give two mutable borrows of the value,
// and each copy releases the lock when dropped. A shared lock_guard would
// unlock the shared mode twice. ref_cell's shared guard counts its copies
// and stays copyable. See UNSAFE_AUDIT.md, B7.
// XFAIL: *
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void ref_mut_copied() safe {
  std2::ref_cell<int> c(1);
  auto m = c.borrow_mut();
  auto m2 = cpy m; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
}

void ref_copied() safe {
  std2::ref_cell<int> c(1);
  auto r = c.borrow();
  auto r2 = cpy r;
}

void mutex_guard_copied() safe {
  std2::mutex<int> m(1);
  auto g = m.lock();
  auto g2 = cpy g; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
}

void shared_mutex_guard_copied() safe {
  std2::shared_mutex<int> m(1);
  auto g = m.lock();
  auto g2 = cpy g; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
}

void shared_mutex_shared_guard_copied() safe {
  std2::shared_mutex<int> m(1);
  auto g = m.lock_shared();
  auto g2 = cpy g; // expected-error-re {{{{(call to (implicitly-)?deleted|no matching constructor)}}}}
}
