// Safe C++ features through C++20 modules. The implicit templates behind
// tuple and array types belong to the global module, so two modules that
// both form `(int, double)` or `[int; 2]` and their importer agree on the
// type. A module's #feature state is stored in it, so the runtime checks of
// its templates are emitted when an importer instantiates them.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 --precompile %S/Inputs/mod-a.cppm -o %t/a.pcm
// RUN: %safecxx -std=c++20 --precompile %S/Inputs/mod-b.cppm -o %t/b.pcm
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -fmodule-file=a=%t/a.pcm -fmodule-file=b=%t/b.pcm %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -g -o - \
// RUN:   -fmodule-file=a=%t/a.pcm -fmodule-file=b=%t/b.pcm %s | FileCheck %s
// expected-no-diagnostics

#feature on safety
import a;
import b;

template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

static_assert(same<decltype(make_pair_a(1, 2.0)), decltype(make_pair_b(1, 2.0))>);
static_assert(same<decltype(make_pair_a(1, 2.0)), (int, double)>);
static_assert(same<decltype(make_array_a()), decltype(make_array_b())>);
static_assert(same<decltype(make_array_b()), [int; 2]>);

// CHECK-DAG: define {{.*}} @_ZW1a2atIiET_U6borrowKu15__safecxx_sliceIS1_Em(
// CHECK-DAG: slice.inbounds
// CHECK-DAG: define {{.*}} @_ZW1a4swapIidE15__safecxx_tupleIJT0_T_EES1_IJS3_S2_EE(

int main() safe {
  (int, double) p = make_pair_b(1, 2.5);
  (double, int) q = swap(p);
  [int; 2] arr = make_array_a();
  arr = make_array_b();
  const [int; dyn]^ s = ^const arr;
  Maybe<int> m = .some(4);
  int x = 1;
  int r = at(s, 1) + unwrap_or(m, 0) + q.1;
  r += deref<int>(&x);
  Foo f { 5 };
  static_assert(impl<Foo, IShow>);
  r += f.IShow::show() + show_it(^const f);
  return r;
}
