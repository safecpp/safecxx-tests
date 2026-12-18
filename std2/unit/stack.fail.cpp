// The element that top() borrows keeps a std2::stack or a
// std2::priority_queue borrowed: it can't be changed while the borrow is in
// use. A copy needs copyable elements, and an ordering has to be safe.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void stack_top_then_push() safe {
  std2::stack<int> s { };
  mut s.push(1);
  const int^ top = s.top(); // expected-note {{shared borrow of 's' created here}}
  mut s.push(2); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  int x = *top; // expected-note {{borrow later used here, through 'top'}}
}

void stack_top_then_pop() safe {
  std2::stack<int> s { };
  mut s.push(1);
  int^ top = mut s.top(); // expected-note {{mutable borrow of 's' created here}}
  mut s.pop(); // expected-error {{cannot mutably borrow 's' while it is mutably borrowed}}
  *top = 2; // expected-note {{borrow later used here, through 'top'}}
}

void queue_top_then_pop() safe {
  std2::priority_queue<int> q { };
  mut q.push(1);
  const int^ top = q.top(); // expected-note {{shared borrow of 'q' created here}}
  mut q.pop(); // expected-error {{cannot mutably borrow 'q' while it is borrowed}}
  int x = *top; // expected-note {{borrow later used here, through 'top'}}
}

void queue_top_then_push() safe {
  std2::priority_queue<int> q { };
  mut q.push(1);
  const int^ top = q.top(); // expected-note {{shared borrow of 'q' created here}}
  mut q.push(2); // expected-error {{cannot mutably borrow 'q' while it is borrowed}}
  int x = *top; // expected-note {{borrow later used here, through 'top'}}
}

void fine() safe {
  std2::stack<int> s { };
  mut s.push(1);
  int x = *s.top();
  mut s.push(x);
  std2::priority_queue<int> q { };
  mut q.push(1);
  int y = *q.top();
  mut q.push(y);
}
