// A thread may outlive the function that starts it, so what it is given must
// not borrow from that function.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void reads(const int^ p) safe { }
void locks(const std2::mutex<int>^ m) safe { }
void counts(const std2::atomic<int>^ a) safe { a.fetch_add(1); }

void borrows_local() safe {
  int x = 1;
  std2::thread t(reads, ^const x); // expected-note {{shared borrow of 'x' created here}}
  t rel.join();
} // expected-error {{'x' goes out of scope while it is still borrowed}}

void borrows_local_mutex() safe {
  std2::mutex<int> m(1);
  std2::thread t(locks, ^const m); // expected-note {{shared borrow of 'm' created here}}
  t rel.join();
} // expected-error {{cannot drop 'm' while it is borrowed}}

void borrows_parameter(const std2::atomic<int>^ a) safe {
  std2::thread t(counts, a); // expected-error {{lifetime may not live long enough: the lifetime of 'a' must outlive /static}}
  t rel.join();
}

void fine(const std2::atomic<int>^/static a) safe {
  std2::thread t(counts, a);
  t rel.join();
}

void lambda_borrows_local() safe {
  int x = 1;
  std2::thread t([p = ^const x]() safe { int y = *p; }); // expected-note {{shared borrow of 'x' created here}}
  t rel.join();
} // expected-error {{'x' goes out of scope while it is still borrowed}}
