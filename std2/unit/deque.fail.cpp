// std2::deque and std2::queue: front, back and operator[] return borrows
// that keep the container borrowed. A push may move every element, so
// changing the container while an element is borrowed is a compile-time
// error, where std::deque leaves a reference to freed memory.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int read(const int^ v) safe { return *v; }

std2::deque<int> three() safe {
  std2::deque<int> d{};
  mut d.push_back(1);
  mut d.push_back(2);
  mut d.push_back(3);
  return rel d;
}

void front() safe {
  std2::deque<int> d = three();
  const int^ first = d.front(); // expected-note {{shared borrow of 'd' created here}}
  mut d.push_back(1); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  read(first); // expected-note {{borrow later used here, through 'first'}}
}

void back() safe {
  std2::deque<int> d = three();
  const int^ last = d.back(); // expected-note {{shared borrow of 'd' created here}}
  mut d.push_front(1); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  read(last); // expected-note {{borrow later used here, through 'last'}}
}

void subscript() safe {
  std2::deque<int> d = three();
  const int^ third = d[2]; // expected-note {{shared borrow of 'd' created here}}
  mut d.pop_front(); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  read(third); // expected-note {{borrow later used here, through 'third'}}
}

// Several shared borrows at once are fine; a change while any is in use is
// not.
void shared_then_clear() safe {
  std2::deque<int> d = three();
  const int^ a = d.front(); // expected-note {{shared borrow of 'd' created here}}
  const int^ b = d.back();
  int sum = *a + *b + d[1];
  mut d.clear(); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  read(a); // expected-note {{borrow later used here, through 'a'}}
}

void front_mut(std2::deque<int>^ d) safe {
  int^ first = mut d.front(); // expected-note {{mutable borrow of '*d' created here}}
  mut d.clear(); // expected-error {{cannot mutably borrow '*d' while it is mutably borrowed}}
  *first = 1; // expected-note {{borrow later used here, through 'first'}}
}

void back_mut(std2::deque<int>^ d) safe {
  int^ last = mut d.back(); // expected-note {{mutable borrow of '*d' created here}}
  mut d.pop_back(); // expected-error {{cannot mutably borrow '*d' while it is mutably borrowed}}
  *last = 1; // expected-note {{borrow later used here, through 'last'}}
}

// Two elements can't be borrowed mutably at once, even different ones.
void two_mutable(std2::deque<int>^ d) safe {
  int^ a = mut d[0]; // expected-note {{mutable borrow of '*d' created here}}
  int^ b = mut d[1]; // expected-error {{cannot mutably borrow '*d' while it is mutably borrowed}}
  *a = *b; // expected-note {{borrow later used here, through 'a'}}
}

// A shared read while an element is borrowed mutably.
void read_while_written(std2::deque<int>^ d) safe {
  int^ a = mut d[0]; // expected-note {{mutable borrow of '*d' created here}}
  std::size_t n = d.size(); // expected-error {{cannot borrow '*d' while it is mutably borrowed}}
  *a = (int)n; // expected-note {{borrow later used here, through 'a'}}
}

void queue_front(std2::queue<int>^ q) safe {
  const int^ next = q.front(); // expected-note {{shared borrow of '*q' created here}}
  mut q.push(1); // expected-error {{cannot mutably borrow '*q' while it is borrowed}}
  read(next); // expected-note {{borrow later used here, through 'next'}}
}

void queue_back(std2::queue<int>^ q) safe {
  const int^ newest = q.back(); // expected-note {{shared borrow of '*q' created here}}
  mut q.pop(); // expected-error {{cannot mutably borrow '*q' while it is borrowed}}
  read(newest); // expected-note {{borrow later used here, through 'newest'}}
}

const int^ dangling(const int^ k) safe {
  std2::deque<int> d{};
  mut d.push_back(*k);
  return d.front(); // expected-error {{cannot drop 'd' while it is borrowed}} expected-note {{shared borrow of 'd' created here}}
}

// None of this is an error.
void fine(std2::deque<int>^ d, std2::queue<int>^ q) safe {
  int first = *d.front();
  mut d.push_back(first);
  *mut d.back() = d[0];
  mut d[0] = *d.back();
  int next = *q.front();
  mut q.push(next);
}
