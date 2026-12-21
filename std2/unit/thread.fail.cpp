// What std2's threading types refuse at compile time: copies of the types
// that are one object by nature, and anything given to a thread that is not
// safe to run there or to send there.
// REQUIRES: safecxx
// The candidates the compiler lists for a rejected thread are in std2.h and
// are not checked here.
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void work() safe { }

void copies() safe {
  std2::mutex<int> m(1);
  std2::mutex<int> m2 = cpy m; // expected-error {{call to deleted constructor of 'std2::mutex<int>'}}
  std2::shared_mutex<int> sm(1);
  std2::shared_mutex<int> sm2 = cpy sm; // expected-error {{call to deleted constructor of 'std2::shared_mutex<int>'}}
  std2::atomic<int> a(1);
  std2::atomic<int> a2 = cpy a; // expected-error {{call to deleted constructor of 'std2::atomic<int>'}}
  std2::atomic_flag f{};
  std2::atomic_flag f2 = cpy f; // expected-error {{call to deleted constructor of 'std2::atomic_flag'}}
  std2::condition_variable cv{};
  std2::condition_variable cv2 = cpy cv; // expected-error {{call to deleted constructor of 'std2::condition_variable'}}
  std2::once_flag o{};
  std2::once_flag o2 = cpy o; // expected-error {{call to deleted constructor of 'std2::once_flag'}}
  std2::latch l(1);
  std2::latch l2 = cpy l; // expected-error {{call to deleted constructor of 'std2::latch'}}
  std2::ref_cell<int> c(1);
  std2::ref_cell<int> c2 = cpy c; // expected-error {{call to deleted constructor of 'std2::ref_cell<int>'}}
  std2::thread t(work);
  std2::thread t2 = cpy t; // expected-error {{call to deleted constructor of 'std2::thread'}}
}

void takes_rc(std2::rc<int> r) safe { }
void takes_weak(std2::rc<int>::weak w) safe { }
void takes_vector(std2::vector<std2::rc<int>> v) safe { }
void takes_cell_arc(std2::arc<std2::cell<int>> a) safe { }
void takes_guard(std2::mutex<int>::lock_guard g) safe { }
void takes_pointer(int* p) safe { }
void not_safe(int x) { }

void not_send() safe {
  std2::rc<int> r(1);
  std2::thread t1(takes_rc, cpy r); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
  std2::thread t2(takes_weak, r.downgrade()); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
  std2::thread t3(takes_vector, std2::vector<std2::rc<int>>{}); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
  std2::thread t4(takes_cell_arc, std2::arc<std2::cell<int>>(std2::cell<int>(1))); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
  int x = 0;
  unsafe { int* p = &x; }
  std2::thread t5(takes_pointer, p); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
}

void guard_to_thread(const std2::mutex<int>^/static m) safe {
  std2::thread t(takes_guard, m.lock()); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
}

void function_not_safe() safe {
  std2::thread t(not_safe, 1); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
}

// A lambda is send when its captures are.
void lambda_not_send() safe {
  std2::rc<int> r(1);
  std2::thread t([r = rel r]() safe { }); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
}

void lambda_not_safe() safe {
  std2::thread t([]() { }); // expected-error {{no matching constructor for initialization of 'std2::thread'}}
}
