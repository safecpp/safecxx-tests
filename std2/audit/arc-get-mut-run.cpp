// arc::get_mut gives a mutable borrow only when no other arc and no weak
// reference exists, and leaves the weak count as it found it (it holds the
// count at a reserved value while it decides). See UNSAFE_AUDIT.md, site 32.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void unique() safe {
  std2::arc<int> a(1);
  {
    auto m = mut a.get_mut();
    CHECK(m.is_some());
    *(rel m).or_panic() = 2;
  }
  CHECK_EQ(*a, 2);
  CHECK_EQ(a.strong_count(), 1u);
  CHECK_EQ(a.weak_count(), 0u);
}

void with_weak() safe {
  std2::arc<int> a(1);
  auto w = a.downgrade();
  {
    auto m = mut a.get_mut();
    CHECK(m.is_none());
  }
  CHECK_EQ(a.weak_count(), 1u);
  CHECK(w.upgrade().is_some());
  drp w;
  CHECK_EQ(a.weak_count(), 0u);
  {
    auto m = mut a.get_mut();
    CHECK(m.is_some());
  }
  CHECK_EQ(a.weak_count(), 0u);
  // A downgrade after get_mut works and is counted.
  auto w2 = a.downgrade();
  CHECK_EQ(a.weak_count(), 1u);
}

void with_copy() safe {
  std2::arc<unit::counted> a(unit::counted(1));
  {
    std2::arc<unit::counted> b = cpy a;
    auto m = mut a.get_mut();
    CHECK(m.is_none());
    CHECK_EQ(b.strong_count(), 2u);
  }
  {
    auto m = mut a.get_mut();
    CHECK(m.is_some());
  }
  CHECK_EQ(unit::live(), 1);
  drp a;
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  unique();
  with_weak();
  with_copy();
  return 0;
}
