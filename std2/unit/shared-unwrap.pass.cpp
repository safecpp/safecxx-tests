// rc and arc: ptr_eq, try_unwrap and make_mut, with one owner, several, and
// weak references; the values are copied only when make_mut must, and
// dropped exactly once.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;

// A value that can't be copied, for which try_unwrap still works.
struct unique {
  std2::box<int> value;
  unique(int v) safe : value(v) { }
  unique(const unique^) = delete;
};

template<template<class> class Shared>
void identity() safe {
  Shared<int> a(1);
  Shared<int> b = cpy a;
  Shared<int> c(1);
  CHECK(a.ptr_eq(^const a));
  CHECK(a.ptr_eq(^const b));
  CHECK(!a.ptr_eq(^const c));
}

template<template<class> class Shared>
void unwrap() safe {
  int before = unit::copies();
  {
    Shared<counted> a(counted(1));
    counted v = (rel a).try_unwrap().or_panic();
    CHECK_EQ(v.value, 1);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // Another owner: the same one comes back.
    Shared<counted> a(counted(2));
    Shared<counted> b = cpy a;
    Shared<counted> back = (rel a).try_unwrap().err_or_panic();
    CHECK(back.ptr_eq(^const b));
    CHECK_EQ(b.strong_count(), 2u);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // A weak reference is left without a value and still frees the counts.
    Shared<counted> a(counted(3));
    auto w = a.downgrade();
    counted v = (rel a).try_unwrap().or_panic();
    CHECK_EQ(v.value, 3);
    CHECK(w.upgrade().is_none());
    auto w2 = cpy w;
    CHECK(w2.upgrade().is_none());
  }
  CHECK_EQ(unit::live(), 0);
  CHECK_EQ(unit::copies(), before);

  Shared<unique> u(unique(4));
  CHECK_EQ(*(rel u).try_unwrap().or_panic().value, 4);
}

template<template<class> class Shared>
void write() safe {
  int before = unit::copies();
  {
    // The only owner writes in place.
    Shared<counted> a(counted(1));
    mut a.make_mut()->value = 2;
    CHECK_EQ(a->value, 2);
    CHECK_EQ(a.strong_count(), 1u);
    CHECK_EQ(unit::copies(), before);

    // With another owner, a gets a copy and b keeps the old value.
    Shared<counted> b = cpy a;
    mut a.make_mut()->value = 3;
    CHECK_EQ(a->value, 3);
    CHECK_EQ(b->value, 2);
    CHECK(!a.ptr_eq(^const b));
    CHECK_EQ(a.strong_count(), 1u);
    CHECK_EQ(b.strong_count(), 1u);
    CHECK_EQ(unit::copies(), before + 1);
    CHECK_EQ(unit::live(), 2);
  }
  CHECK_EQ(unit::live(), 0);
  {
    // Only weak references: the value moves, uncopied, away from them.
    Shared<counted> a(counted(5));
    auto w = a.downgrade();
    mut a.make_mut()->value = 6;
    CHECK_EQ(a->value, 6);
    CHECK(w.upgrade().is_none());
    CHECK_EQ(a.weak_count(), 0u);
    CHECK_EQ(a.strong_count(), 1u);
    CHECK_EQ(unit::copies(), before + 1);
    CHECK_EQ(unit::live(), 1);
    // The new allocation can have weak references of its own.
    auto w2 = a.downgrade();
    CHECK(w2.upgrade().is_some());
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  identity<std2::rc>();
  identity<std2::arc>();
  unwrap<std2::rc>();
  unwrap<std2::arc>();
  write<std2::rc>();
  write<std2::arc>();
  return 0;
}
