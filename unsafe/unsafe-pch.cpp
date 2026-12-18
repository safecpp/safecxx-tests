// Unsafe-qualified types survive a precompiled header.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/unsafe.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note -Xclang -include-pch -Xclang %t/unsafe.pch %s

#ifndef HEADER
#define HEADER

#feature on safety

template<class T, class U> struct is_same {
  static constexpr bool value = false;
};
template<class T> struct is_same<T, T> {
  static constexpr bool value = true;
};

template<class T> struct Box { T t; };

extern unsafe int a;
extern int* unsafe p;
extern const unsafe int* cp;
Box<unsafe int> box();

#else
#feature on safety

static_assert(is_same<decltype(a), unsafe int>::value);
static_assert(is_same<decltype(p), int* unsafe>::value);
static_assert(is_same<decltype(cp), const unsafe int*>::value);
static_assert(is_same<decltype(box()), Box<unsafe int>>::value);
static_assert(!is_same<decltype(box()), Box<int>>::value);

void use() {
  Box<int> b = p; // expected-error {{no viable conversion from 'int *unsafe' to 'Box<int>'}}
}

#endif
