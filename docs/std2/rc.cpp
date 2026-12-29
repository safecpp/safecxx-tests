// The examples of spec/std2-guide/rc.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: rc
void make_rc() safe {
  rc<string> a(string("shared"));
  rc<string> b = cpy a;  // a second owner; the string isn't copied
  drp a;
  assert(*b == "shared");
}

// example: try_new
void try_new() safe {
  match (rc<string>::try_new(string("shared"))) {
    .ok(r)  => assert(*r == "shared" && r.strong_count() == 1);
    .err(s) => assert(s == "shared");  // no memory: the string is back
  };
}

// example: rc with a cell
void rc_with_cell() safe {
  rc<cell<int>> a(cell<int>(1));
  rc<cell<int>> b = cpy a;
  b->set(2);
  assert(a->get() == 2);
}

// example: operator*
void deref() safe {
  rc<int> r(5);
  assert(*r == 5);
}

// example: operator->
void arrow() safe {
  rc<string> r(string("text"));
  assert(r->size() == 4);
}

// example: strong_count
void strong_count() safe {
  rc<int> a(1);
  rc<int> b = cpy a;
  assert(a.strong_count() == 2);
  drp b;
  assert(a.strong_count() == 1);
}

// example: weak_count
void weak_count() safe {
  rc<int> a(1);
  auto w = a.downgrade();
  assert(a.weak_count() == 1 && a.strong_count() == 1);
}

// example: ptr_eq
void ptr_eq() safe {
  rc<int> a(1);
  rc<int> b = cpy a;
  rc<int> c(1);
  assert(a.ptr_eq(b));
  assert(!a.ptr_eq(c));  // equal values, but two of them
}

// example: get_mut
void get_mut() safe {
  rc<int> a(1);
  *(mut a.get_mut()).or_panic() = 2;
  assert(*a == 2);
  rc<int> b = cpy a;
  assert((mut a.get_mut()).is_none());  // b would see the change
}

// example: make_mut
void make_mut() safe {
  rc<int> a(1);
  rc<int> b = cpy a;
  *mut a.make_mut() = 2;  // a gets a value of its own first
  assert(*a == 2 && *b == 1);
}

// example: try_make_mut
void try_make_mut() safe {
  rc<int> a(1);
  rc<int> b = cpy a;
  match (mut a.try_make_mut()) -> void {
    .some(value) => *value = 2;  // a has a value of its own now
    .none        => { }          // no memory: a and b still share 1
  };
  assert(*b == 1);
}

// example: try_unwrap
void try_unwrap() safe {
  rc<string> a(string("text"));
  rc<string> b = cpy a;
  rc<string> back = (rel a).try_unwrap().err_or_panic();  // b is an owner too
  drp b;
  string s = (rel back).try_unwrap().or_panic();
  assert(s == "text");
}

// example: downgrade
void downgrade() safe {
  rc<int> r(1);
  rc<int>::weak w = r.downgrade();
  assert(w.upgrade().is_some());
  drp r;
  assert(w.upgrade().is_none());
}

// example: weak
void copy_weak() safe {
  rc<int> r(1);
  auto w = r.downgrade();
  auto w2 = cpy w;
  assert(r.weak_count() == 2);
}

// example: weak::upgrade
void upgrade() safe {
  rc<int> r(5);
  auto w = r.downgrade();
  rc<int> again = w.upgrade().or_panic();
  drp r;
  assert(*again == 5);  // the new owner keeps the value alive
}

// example: rc of an interface setup
interface speaker {
  string speak(const self^) safe;
};

struct dog {};
impl dog : speaker {
  string speak(const self^) safe override { return string("woof"); }
};

// example: rc of an interface
void rc_of_interface() safe {
  rc<dog> d(dog{});
  rc<dyn speaker> s = cpy d;  // shares the same dog
  assert(d.strong_count() == 2);
  assert(s->speak() == "woof");
  rc<dyn speaker> other(dog{});
  assert(!other.ptr_eq(s));
}

// example: interfaces
void rc_interfaces() safe {
  rc<int> a(1);
  rc<int> b(1);
  assert(a.equal::eq(^const b));  // compares the values
  assert(display_string(^const a) == "1");
  rc<int> c = into<rc<int>>(3);
  assert(*c == 3);
}
// end

int main() {
  make_rc(); try_new(); rc_with_cell(); deref(); arrow(); strong_count(); weak_count();
  ptr_eq(); get_mut(); make_mut(); try_make_mut(); try_unwrap(); downgrade(); copy_weak();
  upgrade(); rc_of_interface(); rc_interfaces();
}
