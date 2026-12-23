// What thread::spawn rejects: a function, argument or result that isn't send,
// what borrows a local variable, a function that isn't safe, and one without a
// result.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

int not_safe();
int reads(const int^ p) safe { return *p; }

void not_safe_function() safe {
  auto h = std2::thread::spawn(not_safe); // expected-error {{no matching function for call to 'spawn'}}
}

void not_send() safe {
  std2::rc<int> p(1);
  auto h = std2::thread::spawn([p = rel p]() safe { return *p; }); // expected-error {{no matching function for call to 'spawn'}}
}

void not_send_argument() safe {
  auto h = std2::thread::spawn([](std2::rc<int> p) safe { return *p; }, std2::rc<int>(1)); // expected-error {{no matching function for call to 'spawn'}}
}

void not_send_result() safe {
  auto h = std2::thread::spawn([]() safe { return std2::rc<int>(1); }); // expected-error {{no matching function for call to 'spawn'}}
}

void borrows_local() safe {
  int x = 1;
  auto h = std2::thread::spawn(reads, ^const x);
  (rel h).join();
} // expected-error {{'x' goes out of scope while it is still borrowed}}

void no_result() safe {
  auto h = std2::thread::spawn([]() safe { }); // expected-error {{no matching function for call to 'spawn'}}
}

void used_twice() safe {
  auto h = std2::thread::spawn([]() safe { return 1; });
  (rel h).join();
  (rel h).join(); // expected-error {{cannot use 'h' of type 'join_handle<decltype(f())>'}}
}
