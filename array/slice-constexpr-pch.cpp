// A constant borrow of a slice keeps its pointer and its length through a
// precompiled header.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/slice.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -include-pch -Xclang %t/slice.pch %s
// expected-no-diagnostics

#ifndef HEADER
#define HEADER
#feature on safety
constexpr [char; 3] digits = {'1', '2', '3'};
constexpr const [char; dyn]^ kept = ^const digits;
constexpr int second(const [char; dyn]^ s) safe { return s[1]; }
#else
#feature on safety
static_assert((*kept)~length == 3);
static_assert(second(kept) == '2');
#endif
