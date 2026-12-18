// [[unsafe::drop_only(T)]] on a class template's destructor: destroying the
// object uses the lifetimes a template argument brought only as far as
// destroying a value of that argument's type does. A container of borrows
// can be destroyed after what its elements borrow, since destroying a borrow
// does nothing; it still cannot be read then. Without the attribute, or when
// the element type has a destructor of its own, the destructor is a use.
// Found by the differential test against rustc (test/tools/borrow-diff.py).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

template<class T> struct holder {
  T value;
  [[unsafe::drop_only(T)]] ~holder() safe {}
};
template<class T> struct reader {
  T value;
  ~reader() safe {}
};
struct logs/(a) {
  const int^/a p;
  ~logs() safe {}
};

// The borrowed object is changed, or gone, before the container is
// destroyed, and the container is not read again.
int vector_outlives_write() safe {
  std2::vector<const int^> v{};
  int x = 1;
  mut v.push_back(^const x);
  x = 2;
  return x;
}

int vector_outlives_element() safe {
  std2::vector<const int^> v{};
  {
    int y = 3;
    mut v.push_back(^const y);
  }
  return 0;
}

int holder_outlives_borrow() safe {
  int x = 1;
  holder<const int^> h{^const x};
  x = 2;
  return x;
}

int nested_drop_only() safe {
  int x = 1;
  holder<std2::vector<const int^>> h{std2::vector<const int^>{}};
  mut h.value.push_back(^const x);
  x = 2;
  return x;
}

// Reading the container afterwards is still a use of the borrow.
int vector_read_after() safe {
  std2::vector<const int^> v{};
  int x = 1;
  mut v.push_back(^const x); // expected-note {{shared borrow of 'x' created here}}
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return static_cast<int>(v.size()); // expected-note {{borrow later used here, through 'v'}}
}

// A destructor without the attribute may read what it holds.
int no_attribute() safe {
  int x = 1;
  reader<const int^> r{^const x}; // expected-note {{shared borrow of 'x' created here}}
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return x; // expected-note {{borrow later used here, through 'r'}}
}

// The element type's own destructor may read its borrow.
int element_with_destructor() safe {
  int x = 1;
  holder<logs> h{logs{^const x}}; // expected-note {{shared borrow of 'x' created here}}
  x = 2; // expected-error {{cannot write to 'x' while it is borrowed}}
  return x; // expected-note {{borrow later used here, through 'h'}}
}

struct not_a_destructor {
  [[unsafe::drop_only(int)]] void f(); // expected-warning {{'unsafe::drop_only' attribute only applies to functions}}
};
