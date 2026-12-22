// Swapping, replacing or assigning a base class subobject leaves the members
// of the derived class alone, also those the compiler puts in the tail
// padding of the base.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O0 %s -o %t && %t
// RUN: %safecxx -std=c++20 -O2 %s -o %t && %t

#feature on safety
#include <std2.h>

struct Base {
  int a;
  char c;
  Base(int a, char c) safe : a(a), c(c) { }
  ~Base() safe { }
};
struct Derived : Base {
  char tail;
  Derived(int a, char c, char tail) safe : Base(a, c), tail(tail) { }
  ~Derived() safe { }
};
static_assert(sizeof(Derived) == sizeof(Base)); // tail is in Base's padding

Base make(int a) safe { return Base(a, 'm'); }
void swap_bases(Base^ x, Base^ y) safe { std2::swap(x, y); }
int replace_base(Base^ x) safe { auto old = std2::replace(x, make(7)); return old.a; }
int exchange_base(Base^ x) safe { auto old = std2::exchange(x, Base(8, 'e')); return old.a; }
void assign_base(Base^ x) safe { *x = make(9); }

int main() safe {
  Derived x(1, 'x', 'X');
  Derived y(2, 'y', 'Y');
  swap_bases(^x, ^y);
  if (x.a != 2 || x.c != 'y' || x.tail != 'X') return 1;
  if (y.a != 1 || y.c != 'x' || y.tail != 'Y') return 2;
  if (replace_base(^x) != 2 || x.a != 7 || x.tail != 'X') return 3;
  if (exchange_base(^x) != 7 || x.a != 8 || x.tail != 'X') return 4;
  assign_base(^x);
  if (x.a != 9 || x.c != 'm' || x.tail != 'X') return 5;
  return 0;
}
