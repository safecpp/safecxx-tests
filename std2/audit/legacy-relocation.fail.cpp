// 'rel' refuses an object of a class defined without the safety feature that
// is not trivially copyable, since it may point into itself. std2 moves its
// elements and arguments as bytes with __rel_read, __rel_write and memcpy, so
// the same rule must stop std2::swap, std2::replace and a vector's growth from
// relocating such an object. Each instantiation that relocates SelfRef is an
// error. Each case is compiled on its own, so that one error does not stand
// for the others. std2::swap is already refused; replace and a vector's
// growth are not. See UNSAFE_AUDIT.md, B5.
// REQUIRES: safecxx
// XFAIL: *
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DSWAP %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DREPLACE %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note -DGROW %s

// Points into itself, as a string with a small buffer does.
struct SelfRef {
  int v;
  int *p;
  SelfRef();
  SelfRef(SelfRef &&) noexcept;
  ~SelfRef();
};

#feature on safety
#include <std2.h>

// expected-error-re@*:* 1+ {{cannot relocate an object of type 'SelfRef'{{.*}}}}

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
