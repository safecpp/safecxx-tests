// 'dyn I' types, their conversions and their calls survive a precompiled
// header, whether each is first used in the header or after it.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -fno-exceptions -x c++-header -Xclang -emit-pch %s -o %t/dyn.pch
// RUN: %safecxx -std=c++20 -fno-exceptions -Xclang -include-pch -Xclang %t/dyn.pch %s -o %t/a.exe
// RUN: %t/a.exe

#ifndef HEADER
#define HEADER
#feature on safety

interface get { int value(const self^) safe; };
interface later { int number(const self^) safe; };
struct A { int x; };
impl A : get { int value(const self^) safe override { return self->x; } };
impl A : later { int number(const self^) safe override { return -self->x; } };

inline int value_of(const dyn get^ g) safe { return g->value(); }
inline int value_a(int n) safe { A a{n}; return value_of(^const a); }
int declared(const dyn later^ l) safe;

#else
#feature on safety

struct B { int x; };
impl B : get { int value(const self^) safe override { return 2 * self->x; } };

int declared(const dyn later^ l) safe { return l->number(); }

int main() safe {
  A a{4};
  B b{5};
  if (value_of(^const a) != 4) return 1;
  if (value_of(^const b) != 10) return 2;
  if (value_a(6) != 6) return 3;
  if (declared(^const a) != -4) return 4;
  return 0;
}
#endif
