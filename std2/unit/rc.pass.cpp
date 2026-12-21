// std2::rc and rc::weak: sharing, ->, *, the strong and weak counts through
// every copy, drop, downgrade and upgrade, get_mut in each state, and the
// value dropped exactly once however long weak references last.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void read() safe {
  std2::rc<int> r(5);
  CHECK_EQ(*r, 5);
  std2::rc<std2::string> s(std2::string("shared"));
  CHECK_EQ(s->size(), 6u);
  CHECK(*s == std2::string_view("shared"));
}

// A copy shares the value; the count follows the copies.
void strong_count() safe {
  {
    std2::rc<unit::counted> a(unit::counted(1));
    CHECK_EQ(a.strong_count(), 1u);
    CHECK_EQ(a.weak_count(), 0u);
    int copies = unit::copies();
    {
      std2::rc<unit::counted> b = cpy a;
      CHECK_EQ(a.strong_count(), 2u);
      CHECK_EQ(b.strong_count(), 2u);
      std2::rc<unit::counted> c = cpy b;
      CHECK_EQ(a.strong_count(), 3u);
      // The same object, not a copy of it.
      unsafe { CHECK(addr *a == addr *c); }
      CHECK_EQ(unit::live(), 1);
      CHECK_EQ(unit::copies(), copies);
    }
    CHECK_EQ(a.strong_count(), 1u);
    // Relocating an rc changes no count.
    std2::rc<unit::counted> moved = rel a;
    CHECK_EQ(moved.strong_count(), 1u);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

// The value lives until the last rc goes, whichever that is.
void last_owner_drops() safe {
  std2::rc<unit::counted> a(unit::counted(2));
  std2::rc<unit::counted> b = cpy a;
  drp a;
  CHECK_EQ(unit::live(), 1);
  CHECK_EQ(b->value, 2);
  CHECK_EQ(b.strong_count(), 1u);
  drp b;
  CHECK_EQ(unit::live(), 0);
}

void weak_counts() safe {
  {
    std2::rc<unit::counted> a(unit::counted(3));
    auto w1 = a.downgrade();
    CHECK_EQ(a.weak_count(), 1u);
    CHECK_EQ(a.strong_count(), 1u);
    {
      auto w2 = cpy w1;
      auto w3 = a.downgrade();
      CHECK_EQ(a.weak_count(), 3u);
    }
    CHECK_EQ(a.weak_count(), 1u);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

// An upgrade is a new strong reference while the value lives.
void upgrade_alive() safe {
  {
    std2::rc<unit::counted> a(unit::counted(4));
    auto w = a.downgrade();
    {
      std2::rc<unit::counted> b = w.upgrade().or_panic();
      CHECK_EQ(b->value, 4);
      CHECK_EQ(a.strong_count(), 2u);
      CHECK_EQ(a.weak_count(), 1u);
    }
    CHECK_EQ(a.strong_count(), 1u);
    CHECK(w.upgrade().is_some());
    CHECK_EQ(a.strong_count(), 1u);
  }
  CHECK_EQ(unit::live(), 0);
}

// When the last rc goes the value is dropped at once; weak references that
// remain give none, and the allocation is freed with the last of them
// (AddressSanitizer checks the leak).
void upgrade_dead() safe {
  std2::rc<unit::counted> a(unit::counted(5));
  auto w1 = a.downgrade();
  auto w2 = cpy w1;
  drp a;
  CHECK_EQ(unit::live(), 0);
  CHECK(w1.upgrade().is_none());
  CHECK(w2.upgrade().is_none());
  drp w1;
  CHECK(w2.upgrade().is_none());
  auto w3 = cpy w2;
  CHECK(w3.upgrade().is_none());
}

// An rc upgraded from a weak reference keeps the value alive by itself.
void upgrade_outlives_original() safe {
  std2::rc<unit::counted> a(unit::counted(6));
  auto w = a.downgrade();
  std2::rc<unit::counted> b = w.upgrade().or_panic();
  drp a;
  CHECK_EQ(unit::live(), 1);
  CHECK_EQ(b->value, 6);
  CHECK_EQ(b.strong_count(), 1u);
  drp b;
  CHECK_EQ(unit::live(), 0);
  CHECK(w.upgrade().is_none());
}

bool can_write(std2::rc<int>^ r) safe {
  return match(r.get_mut()) { .some(_) => true; .none => false; };
}

// Writing needs the only strong reference and no weak ones.
void get_mut_states() safe {
  std2::rc<int> a(1);
  CHECK(can_write(^a));
  match(mut a.get_mut()) { .some(p) => void(*p = 2); .none => void(); };
  CHECK_EQ(*a, 2);
  {
    std2::rc<int> b = cpy a;
    CHECK(!can_write(^a));
    CHECK(!can_write(^b));
  }
  CHECK(can_write(^a));
  {
    auto w = a.downgrade();
    CHECK(!can_write(^a));
  }
  CHECK(can_write(^a));
}

// Interior mutability is how a shared value changes.
void with_cell() safe {
  std2::rc<std2::cell<int>> a(std2::cell<int>(1));
  std2::rc<std2::cell<int>> b = cpy a;
  b->set(7);
  CHECK_EQ(a->get(), 7);
}

int main() safe {
  read();
  strong_count();
  last_owner_drops();
  weak_counts();
  upgrade_alive();
  upgrade_dead();
  upgrade_outlives_original();
  get_mut_states();
  with_cell();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
