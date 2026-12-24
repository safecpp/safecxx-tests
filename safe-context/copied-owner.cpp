// The copy constructor and the assignment operator that the language gives a
// class copy the bytes of its members. For a class with a destructor that
// makes two objects that own one thing, so a safe context can't use them; an
// assignment relocates the new value into the object, whether it has the
// class's type or converts to it.
// REQUIRES: safecxx-borrowck, asan
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s
// RUN: %safecxx -std=c++20 -g -fsanitize=address %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>

using std2::box;
using std2::vector;

// A class that owns memory, written without thinking of copies.
class handle { // #handle
  int* unsafe p_;

public:
  explicit handle(int x) safe : p_(nullptr) { unsafe { p_ = new int(x); } }
  ~handle() safe { delete p_; }
  int get(const self^) safe { return *self->p_; }
};

struct wrapper {
  box<int> value;
  wrapper(int x) safe : value(box<int>(x)) { }
};

struct source {
  operator wrapper() const safe { return wrapper(6); }
};

struct aggregate {
  int n;
  vector<int> v;
};

template<class T, class U>
void assign(T^ to, U from) safe { *to = rel from; }

int main() safe {
  wrapper w(1);
  w = 2;
  w = wrapper(3);
  w = {4};
  (w = 5) = source{};
  if (*w.value != 6) std2::panic("w");
  bool first = *w.value == 6;
  w = first ? wrapper(7) : wrapper(8);
  assign(^w, 9);
  if (*w.value != 9) std2::panic("assign");
  aggregate a{1, {}};
  mut a.v.push_back(1);
  a = {2, {}};
  if (a.n != 2 || !a.v.empty()) std2::panic("a");
  handle h(1);
  h = handle(2);
  handle i = rel h;
  h = rel i;
  if (h.get() != 2) std2::panic("h");
}

#ifdef ERRORS
struct holder { handle h; };
struct derived : handle { derived() safe : handle(1) { } };

void copies() safe {
  handle a(1);
  handle b = cpy a; // expected-error {{copying 'handle' is unsafe in a safe context, because it copies the bytes of an object of class 'handle', whose destructor would then run for both objects}}
  // expected-note@#handle 0+ {{'handle' has a destructor and an implicit copy}}
  holder c{handle(1)};
  holder d = cpy c; // expected-error {{copying 'holder' is unsafe in a safe context, because it copies the bytes of an object of class 'handle'}}
  derived e{};
  derived f = cpy e; // expected-error {{copying 'derived' is unsafe}}
  [handle; 2] g {handle(1), handle(2)};
  [handle; 2] h = cpy g; // expected-error {{of class 'handle'}}
  (handle, int) i {handle(1), 2};
  (handle, int) j = cpy i; // expected-error {{of class 'handle'}}
  auto k = [x = handle(1)]() safe { };
  auto l = cpy k; // expected-error {{of class 'handle'}}
}

void operators() safe {
  wrapper a(1);
  wrapper b(2);
  mut a.operator=(b); // expected-error {{assigning with the implicit assignment operator of 'wrapper' is unsafe in a safe context}}
  mut a.operator=(3); // expected-error {{assigning with the implicit assignment operator of 'wrapper'}}
  // expected-note@std2/core.h:* 0+ {{has a destructor and an implicit copy assignment operator}}
}
#endif
