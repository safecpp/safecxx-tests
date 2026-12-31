// Declarations in a linkage-specification of a module are attached to the
// global module, as in the std2 module. An importer finds their
// implementations of interfaces, the tuple and array types they use are the
// importer's, and their templates still see the module's global module
// fragment and its other declarations when the importer instantiates them.
// REQUIRES: safecxx, split-file
// RUN: rm -rf %t && mkdir -p %t && split-file %s %t
// RUN: %safecxx -std=c++20 --precompile %t/m.cppm -o %t/m.pcm
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -fmodule-file=m=%t/m.pcm %t/use.cpp
// A module without a global module fragment.
// RUN: %safecxx -std=c++20 -DNO_FRAGMENT --precompile %t/no-fragment.cppm -o %t/n.pcm
// RUN: %safecxx -std=c++20 -DNO_FRAGMENT -fsyntax-only -Xclang -verify -fmodule-file=m=%t/n.pcm %t/use.cpp

//--- m.cppm
module;
void in_fragment(int) noexcept;
export module m;
#include "body.h"

//--- no-fragment.cppm
export module m;
#include "body.h"

//--- body.h
#feature on safety

void not_exported(int) noexcept;

export extern "C++" {
namespace n {
interface I { int f(const self^) safe; };
struct P {};
template<class T> struct Q {};
impl int : I { int f(const self^) safe override { return 1; } };
impl P : I { int f(const self^) safe override { return 2; } };
template<class T> impl Q<T> : I { int f(const self^) safe override { return 3; } };

template<class T> (T, int) pair(T t) safe { return (t, 1); }
inline [int; 2] array() safe { return [int; 2] {1, 2}; }

template<class T> void calls(T t) {
#ifndef NO_FRAGMENT
  ::in_fragment(t);
#endif
  ::not_exported(t);
}
}
}

//--- use.cpp
// expected-no-diagnostics
#feature on safety
import m;

static_assert(impl<int, n::I>);
static_assert(impl<n::P, n::I>);
static_assert(impl<n::Q<int>, n::I>);
static_assert(!impl<char, n::I>);

int main() safe {
  (int, int) p = n::pair(1);
  [int; 2] a = n::array();
  unsafe { n::calls(1); }
  n::P implementer {};
  return p.0 + a[1] + implementer.n::I::f();
}
