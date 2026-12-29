// The examples of spec/std2-guide/arc.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: arc
void arc_construct() safe {
  arc<string> a(string("shared"));
  arc<string> b = cpy a;  // another owner of the same string
  thread t([b = rel b]() safe { assert(b->size() == 6); });
  (rel t).join();
  assert(*a == "shared");
}

// example: arc::operator*
void arc_deref() safe {
  arc<int> a(5);
  assert(*a == 5);
}

// example: arc::operator->
void arc_arrow() safe {
  arc<atomic<int>> hits(atomic<int>(0));
  arc<atomic<int>> same = cpy hits;
  same->fetch_add(1);
  assert(hits->load() == 1);
}

// example: arc::get_mut
void arc_get_mut() safe {
  arc<int> a(1);
  *mut a.get_mut().or_panic() = 2;
  assert(*a == 2);
  arc<int> b = cpy a;
  assert((mut a.get_mut()).is_none());  // 'b' shares the value
}

// example: arc::make_mut
void arc_make_mut() safe {
  arc<int> a(1);
  arc<int> b = cpy a;
  *mut a.make_mut() = 2;  // 'a' gets a value of its own first
  assert(*a == 2 && *b == 1);
}

// example: arc::try_make_mut
void arc_try_make_mut() safe {
  arc<int> a(1);
  arc<int> b = cpy a;
  match (mut a.try_make_mut()) -> void {
    .some(value) => *value = 2;  // 'a' has a value of its own now
    .none        => { }          // no memory: both still share 1
  };
  assert(*b == 1);
}

// example: arc::try_unwrap
void arc_try_unwrap() safe {
  arc<string> a(string("text"));
  arc<string> b = cpy a;
  arc<string> back = (rel a).try_unwrap().err_or_panic();  // 'b' shares it
  drp b;
  string s = (rel back).try_unwrap().or_panic();
  assert(s == "text");
}

// example: arc::ptr_eq
void arc_ptr_eq() safe {
  arc<int> a(1);
  arc<int> b = cpy a;
  arc<int> c(1);
  assert(a.ptr_eq(b));
  assert(!a.ptr_eq(c));  // equal, but another value
}

// example: arc::downgrade
void arc_downgrade() safe {
  arc<int> a(5);
  arc<int>::weak w = a.downgrade();
  assert(*w.upgrade().or_panic() == 5);
  drp a;
  assert(w.upgrade().is_none());
}

// example: arc::strong_count
void arc_strong_count() safe {
  arc<int> a(1);
  arc<int> b = cpy a;
  assert(a.strong_count() == 2);
  drp b;
  assert(a.strong_count() == 1);
}

// example: arc::weak_count
void arc_weak_count() safe {
  arc<int> a(1);
  auto w = a.downgrade();
  assert(a.weak_count() == 1 && a.strong_count() == 1);
}

// example: arc::weak
void weak_copy() safe {
  arc<int> a(1);
  arc<int>::weak w = a.downgrade();
  arc<int>::weak other = cpy w;
  assert(a.weak_count() == 2);
}

// example: arc::weak::upgrade
void weak_upgrade() safe {
  arc<int> a(5);
  auto w = a.downgrade();
  match (w.upgrade()) {
    .some(owner) => assert(*owner == 5);
    .none => assert(false);
  };
}

// example: arc<dyn I> setup
interface shape {
  int area(const self^) safe;
};
struct square { int side; };
impl square : shape {
  int area(const self^) safe override { return self->side * self->side; }
};

// example: arc<dyn I>
void arc_dyn() safe {
  arc<dyn shape> a(square{3});
  arc<square> s(square{4});
  arc<dyn shape> b = cpy s;  // shares the square with 's'
  assert(a->area() == 9 && b->area() == 16);
  assert(s.strong_count() == 2);

  arc<dyn shape + send + sync> c(square{5});
  int area = thread::spawn([c = rel c]() safe { return c->area(); }).join();
  assert(area == 25);
}
// end

// example: try_new
void arc_try_new() safe {
  match (arc<string>::try_new(string("shared"))) {
    .ok(a)  => assert(*a == "shared" && a.strong_count() == 1);
    .err(s) => assert(s == "shared");  // no memory: the string is back
  };
}
// end

int main() {
  arc_try_new(); arc_try_make_mut();
  arc_construct(); arc_deref(); arc_arrow(); arc_get_mut(); arc_make_mut();
  arc_try_unwrap(); arc_ptr_eq(); arc_downgrade(); arc_strong_count();
  arc_weak_count(); weak_copy(); weak_upgrade(); arc_dyn();
}
