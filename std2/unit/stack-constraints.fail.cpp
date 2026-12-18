// std2::stack copies only copyable elements; std2::priority_queue needs an
// ordering that safe code can call, and its top element can't be written.
// Only the errors are checked; the notes that explain each one name lines
// of std2.h.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void copy_of_uncopyable(const std2::stack<int^>^ s) safe {
  std2::stack<int^> c = cpy *s; // expected-error {{no matching constructor for initialization of 'std2::stack<int ^>'}}
}

struct unchecked_order {
  bool operator()(self const^, const int^ a, const int^ b) { return *a < *b; }
};

void ordering_not_safe() safe {
  std2::priority_queue<int, unchecked_order> q { }; // expected-error {{no matching constructor for initialization of 'std2::priority_queue<int, unchecked_order>'}}
  std2::priority_queue<int, unchecked_order> r(unchecked_order{}); // expected-error {{no matching constructor for initialization of 'std2::priority_queue<int, unchecked_order>'}}
}

struct unordered { int value; };

// The default order is `<`, which this element doesn't have; the queue can
// be declared, and the first push is the error.
void element_without_order() safe {
  std2::priority_queue<unordered> q { };
  mut q.push(unordered{1}); // expected-error@*:* {{invalid operands to binary expression ('const unordered' and 'const unordered')}}
}

void top_is_read_only() safe {
  std2::priority_queue<int> q { };
  mut q.push(1);
  *mut q.top() = 5; // expected-error {{read-only variable is not assignable}}
}
