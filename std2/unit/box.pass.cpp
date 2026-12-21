// std2::box: construction, make_default, borrow, *, ->, get, copy, leak,
// into_inner and drop; unique_ptr (an optional box) and its niche layout.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

struct point {
  int x;
  int y;
};

void construct_and_read() safe {
  std2::box<int> b(7);
  CHECK_EQ(*b, 7);
  CHECK_EQ(*b.borrow(), 7);
  std2::box<std2::string> s(std2::string("boxed"));
  CHECK(*s == std2::string_view("boxed"));
  CHECK_EQ(s->size(), 5u);
}

void make_default() safe {
  auto b = std2::box<int>::make_default();
  CHECK_EQ(*b, 0);
  auto p = std2::box<point>::make_default();
  CHECK_EQ(p->x, 0);
  CHECK_EQ(p->y, 0);
}

// The mutable forms write through to the one value.
void write_through() safe {
  std2::box<int> b(1);
  *mut b = 2;
  CHECK_EQ(*b, 2);
  int^ r = mut b.borrow();
  *r = 3;
  CHECK_EQ(*b, 3);

  std2::box<point> p(point{1, 2});
  mut p->x = 10;
  CHECK_EQ(p->x, 10);
  CHECK_EQ(p->y, 2);
  const std2::box<point>^ shared = ^const p;
  CHECK_EQ((*shared)->x, 10);
  CHECK_EQ((**shared).y, 2);
  CHECK_EQ(shared.borrow()->y, 2);
}

// get() is the address of the value and does not change while the box lives
// or when the box itself is relocated.
void get_is_stable() safe {
  std2::box<int> b(4);
  int* p = b.get();
  unsafe { CHECK_EQ(*p, 4); }
  std2::box<int> moved = rel b;
  CHECK(moved.get() == p);
  unsafe { CHECK(p == addr *moved.borrow()); }
}

// A copy is a second allocation holding a copy of the value.
void copy_is_independent() safe {
  {
    std2::box<unit::counted> a(unit::counted(1));
    int copies = unit::copies();
    std2::box<unit::counted> b = cpy a;
    CHECK_EQ(unit::copies(), copies + 1);
    CHECK_EQ(unit::live(), 2);
    CHECK(a.get() != b.get());
    mut b->value = 2;
    CHECK_EQ(a->value, 1);
    CHECK_EQ(b->value, 2);
  }
  CHECK_EQ(unit::live(), 0);
}

// Dropping the box drops the value once.
void drop_once() safe {
  {
    std2::box<unit::counted> a(unit::counted(1));
    CHECK_EQ(unit::live(), 1);
    std2::box<unit::counted> b = rel a;
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    std2::box<unit::counted> c(unit::counted(2));
    drp c;
    CHECK_EQ(unit::live(), 0);
  }
  CHECK_EQ(unit::live(), 0);
}

// into_inner gives the value back and frees the allocation without dropping
// the value.
void into_inner() safe {
  {
    std2::box<unit::counted> b(unit::counted(8));
    int copies = unit::copies();
    unit::counted c = b rel.into_inner();
    CHECK_EQ(c.value, 8);
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(unit::copies(), copies);
  }
  CHECK_EQ(unit::live(), 0);
  std2::box<std2::string> s(std2::string("out"));
  std2::string out = s rel.into_inner();
  CHECK(out == std2::string_view("out"));
}

// leak gives up ownership: nothing is dropped until a box is made from the
// pointer again.
void leak_and_reclaim() safe {
  std2::box<unit::counted> b(unit::counted(3));
  unit::counted* p = b rel.leak();
  CHECK_EQ(unit::live(), 1);
  unsafe { CHECK_EQ(p->value, 3); }
  {
    unsafe { std2::box<unit::counted> again(p); }
    CHECK_EQ(again->value, 3);
    CHECK(again.get() == p);
  }
  CHECK_EQ(unit::live(), 0);
}

void nested() safe {
  std2::box<std2::box<int>> bb(std2::box<int>(5));
  CHECK_EQ(**bb, 5);
  **mut bb = 6;
  CHECK_EQ(**bb, 6);
}

// unique_ptr is an optional box, and the empty state costs no storage.
void unique_ptr() safe {
  static_assert(sizeof(std2::unique_ptr<int>) == sizeof(int*));
  static_assert(sizeof(std2::box<int>) == sizeof(int*));
  std2::unique_ptr<int> none = .none;
  CHECK(none.is_none());
  std2::unique_ptr<int> some = .some(std2::box<int>(9));
  CHECK(some.is_some());
  std2::box<int> b = (rel some).or_panic();
  CHECK_EQ(*b, 9);
  {
    std2::unique_ptr<unit::counted> owned = .some(std2::box<unit::counted>(unit::counted(1)));
    CHECK_EQ(unit::live(), 1);
    std2::unique_ptr<unit::counted> taken = mut owned.take();
    CHECK(owned.is_none());
    CHECK(taken.is_some());
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  construct_and_read();
  make_default();
  write_through();
  get_is_stable();
  copy_is_independent();
  drop_once();
  into_inner();
  leak_and_reclaim();
  nested();
  unique_ptr();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
