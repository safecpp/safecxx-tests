// std2 utility: manually_drop (get, destroy, and that it never drops by
// itself), forget, unsafe_cell (get) and replace.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

// The value is reachable through get(), and leaving scope does not drop it.
void manually_drop_keeps() safe {
  int before = unit::live();
  {
    std2::manually_drop<unit::counted> m(unit::counted(5));
    CHECK_EQ(m.get()->value, 5);
    CHECK_EQ(unit::live(), before + 1);
  }
  CHECK_EQ(unit::live(), before + 1);
}

// destroy() runs the destructor, once, when the owner asks.
void manually_drop_destroy() safe {
  int before = unit::live();
  {
    std2::manually_drop<unit::counted> m(unit::counted(6));
    CHECK_EQ(unit::live(), before + 1);
    unsafe { mut m.destroy(); }
    CHECK_EQ(unit::live(), before);
  }
  CHECK_EQ(unit::live(), before);
}

void manually_drop_trivial() safe {
  std2::manually_drop<int> m(7);
  CHECK_EQ(*m.get(), 7);
}

// forget takes the value and never drops it.
void forget_skips_drop() safe {
  int before = unit::live();
  std2::forget(unit::counted(1));
  CHECK_EQ(unit::live(), before + 1);
  unit::counted c(2);
  std2::forget(rel c);
  CHECK_EQ(unit::live(), before + 2);
  std2::forget(3);
}

// The cell hands out a pointer to its value through a shared borrow.
constexpr void unsafe_cell_get() safe {
  std2::unsafe_cell<int> c(4);
  const std2::unsafe_cell<int>^ shared = ^const c;
  unsafe {
    int* p = shared.get();
    CHECK_EQ(*p, 4);
    *p = 9;
    CHECK_EQ(*c.get(), 9);
    CHECK(c.get() == shared.get());
  }
  std2::unsafe_cell<int> zero{};
  unsafe { *zero.get() = 1; CHECK_EQ(*zero.get(), 1); }
}

// replace stores the new value and returns the old; nothing is dropped or
// copied on the way.
void replace_values() safe {
  int x = 1;
  int old = std2::replace(^x, 2);
  CHECK_EQ(old, 1);
  CHECK_EQ(x, 2);

  std2::string s("first");
  std2::string was = std2::replace(^s, std2::string("second"));
  CHECK(was == std2::string_view("first"));
  CHECK(s == std2::string_view("second"));

  int before = unit::live();
  int copies = unit::copies();
  {
    unit::counted c(10);
    unit::counted prior = std2::replace(^c, unit::counted(11));
    CHECK_EQ(prior.value, 10);
    CHECK_EQ(c.value, 11);
    CHECK_EQ(unit::live(), before + 2);
    CHECK_EQ(unit::copies(), copies);
  }
  CHECK_EQ(unit::live(), before);
}

// The same checks in constant expressions, for the tests that can run in one.
ALSO_CONSTANT(unsafe_cell_get);

int main() safe {
  replace_values();
  CHECK_EQ(unit::live(), 0);
  unsafe_cell_get();
  manually_drop_trivial();
  manually_drop_destroy();
  CHECK_EQ(unit::live(), 0);
  // The two tests below leave objects undropped on purpose: one from
  // manually_drop, two from forget.
  manually_drop_keeps();
  forget_skips_drop();
  CHECK_EQ(unit::live(), 3);
  return 0;
}
