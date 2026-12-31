// A pointer to a slice is two words. Inline asm can't take one in a register,
// and blocks, OpenMP regions and captured statements can't capture a reference
// to a slice; a pointer to it and its parts work.
// REQUIRES: safecxx, split-file
// RUN: split-file %s %t
// RUN: %safecxx -std=c++20 -fblocks -fopenmp -S -o /dev/null -Xclang -verify -I %t %t/captures.cpp
// RUN: %safecxx -std=c++20 -fblocks -fopenmp -O1 -S -o /dev/null -DOK -Xclang -verify=ok -I %t %t/captures.cpp
// RUN: %safecxx -std=c++20 -S -o /dev/null -Xclang -verify %t/asm.cpp

//--- slices.h
#pragma once
#feature on safety
using slice = [int; dyn];
inline int first(const slice& s) { return s[0]; }

//--- captures.cpp
// `^` starts a block here, so the dialect is on in the header only.
// expected-warning@slices.h:* {{blocks can't be used there}} ok-warning@slices.h:* {{blocks can't be used there}}
#include "slices.h"

#ifndef OK
int block(slice& s) { // expected-note {{'s' declared here}}
  int (^b)() = ^{ return first(s); }; // expected-error {{a block cannot capture 's' of type 'slice &' (aka '[int; dyn] &'); use a pointer or a borrow}}
  return b();
}

int parallel(slice& s) { // expected-note {{'s' declared here}}
  int t = 0;
#pragma omp parallel for reduction(+ : t)
  for (int i = 0; i < 3; ++i) t += first(s); // expected-error {{a captured region cannot capture 's'}}
  return t;
}

int region(slice& s) { // expected-note {{'s' declared here}}
  int t = 0;
#pragma clang __debug captured
  { t = first(s); } // expected-error {{a captured region cannot capture 's'}}
  return t;
}

#else
int block(slice* s) {
  int (^b)() = ^{ return first(*s); };
  __block slice* p = s;
  int (^c)() = ^{ return first(*p); };
  return b() + c();
}

int regions(slice* s) {
  int t = 0;
#pragma omp parallel for reduction(+ : t) firstprivate(s)
  for (int i = 0; i < 3; ++i) t += first(*s);
#pragma omp task firstprivate(s)
  { t += first(*s); }
#pragma clang __debug captured
  { t += first(*s); }
  return t;
}

// A lambda captures the reference with its length.
int lambda(slice& s) {
  return [&] { return first(s); }();
}
#endif

//--- asm.cpp
#feature on safety
using slice = [int; dyn];

void operands(slice* p, const slice^ b, int* q) {
  __asm__ volatile("" : : "r"(p)); // expected-error {{'slice *' (aka '[int; dyn] *') is two words and cannot be the operand of asm constraint 'r'; pass its address and its length or method table separately}}
  __asm__ volatile("" : : "r"(b)); // expected-error {{is two words and cannot be the operand of asm constraint 'r'}}
  __asm__ volatile("" : "=r"(p));  // expected-error {{is two words and cannot be the operand of asm constraint '=r'}}
  __asm__ volatile("" : "+r"(p));  // expected-error {{is two words and cannot be the operand of asm constraint '+r'}}

  __asm__ volatile("" : : "m"(p));
  __asm__ volatile("" : "+m"(p));
  __asm__ volatile("" : : "r"((*p)~as_pointer), "r"((*p)~length));
  __asm__ volatile("" : "+r"(q));
}
