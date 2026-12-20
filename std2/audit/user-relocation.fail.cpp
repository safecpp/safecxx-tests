// std2 moves its elements and arguments as bytes with __rel_read, __rel_write
// and memcpy. A type whose relocation constructor is user-defined keeps its
// invariant in that constructor (here, a pointer into the object), so
// relocating it as bytes would leave the pointer aimed at the old storage.
// Each instantiation that would relocate it is an error. Each case is
// compiled on its own, so that one error does not stand for the others.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DSWAP %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DREPLACE %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DGROW %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DDEQUE %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DMEMBER %s

#feature on safety
#include <std2.h>

// expected-error-re@*:* 1+ {{cannot relocate an object of type {{.*}}: relocating it runs a user-defined relocation constructor{{.*}}}}

struct SelfRef {
  int v;
  int *self;
  SelfRef() : v(0), self(&v) {}
  operator rel(SelfRef s) { v = s.v; self = &v; }
};

struct Holder {
  SelfRef s;
};

#ifdef SWAP
void swapped() {
  SelfRef a;
  SelfRef b;
  std2::swap(^a, ^b);
}
#endif

#ifdef REPLACE
void replaced() {
  SelfRef a;
  SelfRef old = std2::replace(^a, SelfRef());
}
#endif

#ifdef GROW
void vector_grows() {
  std2::vector<SelfRef> v;
  for (int i = 0; i < 10; ++i)
    mut v.push_back(SelfRef());
}
#endif

#ifdef DEQUE
void deque_grows() {
  std2::deque<SelfRef> d;
  for (int i = 0; i < 10; ++i)
    mut d.push_back(SelfRef());
}
#endif

#ifdef MEMBER
void vector_of_holder() {
  std2::vector<Holder> v;
  mut v.push_back(Holder{});
}
#endif
