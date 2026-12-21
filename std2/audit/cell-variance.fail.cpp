// A cell's value can be written through a shared borrow of the cell, so the
// lifetimes in the cell's type are invariant, as in Rust's UnsafeCell<T>. A
// shared borrow of a cell<const int^/long> can't be passed as one of a
// cell<const int^/short>: otherwise the callee could store the short borrow
// and the caller read it after it ended. The rule is that of every class
// with a 'mutable' member, which is how unsafe_cell holds its value.
// A class without one stays covariant. See UNSAFE_AUDIT.md, B10.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void store_cell/(a)(const std2::cell<const int^/a>^ c, const int^/a v) safe {
  c->set(v);
}

int cell_case() safe {
  int x = 1;
  std2::cell<const int^> c(^x);
  {
    int y = 2;
    store_cell(^c, ^y);
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *c.get();
}

void store_unsafe_cell/(a)(const std2::unsafe_cell<const int^/a>^ c,
                           const int^/a v) safe {
  unsafe { *c->get() = v; }
}

int unsafe_cell_case() safe {
  int x = 1;
  std2::unsafe_cell<const int^> c(^x);
  {
    int y = 2;
    store_unsafe_cell(^c, ^y);
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  unsafe { return **c.get(); }
}

void store_ref_cell/(a)(const std2::ref_cell<const int^/a>^ c,
                        const int^/a v) safe {
  auto m = c->borrow_mut();
  *mut m = v;
}

int ref_cell_case() safe {
  int x = 1;
  std2::ref_cell<const int^> c(^x);
  {
    int y = 2;
    store_ref_cell(^c, ^y);
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return **c.borrow();
}

// A user class with a mutable member follows the same rule.
template<class T>
struct memo {
  mutable T last;
  void remember(const self^, T v) safe { unsafe { self->last = v; } }
};

void store_memo/(a)(const memo<const int^/a>^ m, const int^/a v) safe {
  m->remember(v);
}

int memo_case() safe {
  int x = 1;
  memo<const int^> m { ^x };
  {
    int y = 2;
    store_memo(^m, ^y);
  } // expected-error {{'y' goes out of scope while it is still borrowed}}
  return *m.last;
}

// Without a mutable member the class is covariant: a shared borrow of it
// may be passed where a shorter lifetime is expected.
template<class T>
struct plain {
  T value;
};

int read_plain/(a)(const plain<const int^/a>^ p, const int^/a v) safe {
  return *p->value + *v;
}

int plain_case() safe {
  int x = 1;
  plain<const int^> p { ^x };
  int r = 0;
  {
    int y = 2;
    r = read_plain(^p, ^y);
  }
  return r + *p.value;
}
