// The examples of spec/std2-guide/cells.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: cell
void make_cell() safe {
  cell<int> c(1);
  cell<int> copy = cpy c;
  copy.set(2);
  assert(c.get() == 1 && copy.get() == 2);
}

// example: cell::get
void cell_get() safe {
  cell<int> c(5);
  int value = c.get();
  c.set(6);
  assert(value == 5);  // a copy, so it doesn't follow the cell
}

// example: cell::set setup
struct page {
  string text;
  cell<int> views;  // can change in a page that is only borrowed as const
};

void show(const page^ p) safe {
  p->views.set(p->views.get() + 1);
}

// example: cell::set
void cell_set() safe {
  page p{string("Hello"), cell<int>(0)};
  show(p);
  show(p);
  assert(p.views.get() == 2);
}

// example: cell::replace
void cell_replace() safe {
  cell<int> c(1);
  int old = c.replace(2);
  assert(old == 1 && c.get() == 2);
}

// example: ref_cell
void make_ref_cell() safe {
  ref_cell<string> name(string("Ada"));
  const ref_cell<string>^ shared = name;
  {
    auto m = shared.borrow_mut();
    mut (*mut m).append(" Lovelace");
  }  // m is dropped here, which ends the borrow
  assert(*shared.borrow() == "Ada Lovelace");
}

// example: ref_cell::borrow
void ref_cell_borrow() safe {
  ref_cell<int> c(10);
  auto a = c.borrow();
  auto b = c.borrow();  // any number of readers
  assert(*a + *b == 20);
}

// example: ref_cell::try_borrow
void ref_cell_try_borrow() safe {
  ref_cell<int> c(10);
  assert(c.try_borrow().is_some());
  auto writer = c.borrow_mut();
  assert(c.try_borrow().is_none());
}

// example: ref_cell::borrow_mut
void ref_cell_borrow_mut() safe {
  ref_cell<int> c(10);
  {
    auto m = c.borrow_mut();
    *mut m += 1;
  }
  assert(*c.borrow() == 11);
}

// example: ref_cell::try_borrow_mut
void ref_cell_try_borrow_mut() safe {
  ref_cell<int> c(10);
  {
    auto reader = c.borrow();
    assert(c.try_borrow_mut().is_none());
  }
  assert(c.try_borrow_mut().is_some());
}

// example: ref_cell::get_mut
void ref_cell_get_mut() safe {
  ref_cell<int> c(10);
  *mut c.get_mut() = 20;
  assert(*c.borrow() == 20);
}

// example: ref
void copy_ref() safe {
  ref_cell<int> c(10);
  auto first = c.borrow();
  auto second = cpy first;
  drp first;
  assert(c.try_borrow_mut().is_none());  // second still reads
  drp second;
  assert(c.try_borrow_mut().is_some());
}

// example: ref::operator*
void ref_deref() safe {
  ref_cell<string> c(string("text"));
  auto r = c.borrow();
  assert((*r).size() == 4);
}

// example: ref_mut::operator*
void ref_mut_deref() safe {
  ref_cell<int> c(1);
  auto m = c.borrow_mut();
  *mut m = 2;
  assert(*m == 2);
}

// example: unsafe_cell
void make_unsafe_cell() safe {
  unsafe_cell<int> c(1);
  unsafe_cell<int> copy = cpy c;
  unsafe {
    *copy.get() = 2;  // nothing else uses the value now
    assert(*c.get() == 1 && *copy.get() == 2);
  }
}

// example: unsafe_cell::get setup
// Counts calls, also through a shared borrow.
class counter {
  unsafe_cell<int> n_;

public:
  counter() safe : n_(0) {}

  int next(const self^) safe {
    // No borrow of the value ever leaves this class, so none is live here.
    unsafe { return ++*self->n_.get(); }
  }
};

// example: unsafe_cell::get
void unsafe_cell_get() safe {
  counter c;
  const counter^ shared = c;
  assert(shared.next() == 1);
  assert(shared.next() == 2);
}
// end

int main() {
  make_cell(); cell_get(); cell_set(); cell_replace(); make_ref_cell();
  ref_cell_borrow(); ref_cell_try_borrow(); ref_cell_borrow_mut();
  ref_cell_try_borrow_mut(); ref_cell_get_mut(); copy_ref(); ref_deref();
  ref_mut_deref(); make_unsafe_cell(); unsafe_cell_get();
}
