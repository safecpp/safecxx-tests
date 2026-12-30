// Instantiating templates that use each Safe C++ feature gives the same code
// whether the templates come from a header or from a precompiled header,
// including the runtime checks that depend on the #feature state of the
// header. Debug info is emitted too.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -g -I %S/Inputs %s -o %t/direct.ll
// RUN: %safecxx -std=c++20 -x c++-header %S/Inputs/all-features.h -o %t/all-features.pch
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -g -DPCH -include-pch %t/all-features.pch %s -o %t/pch.ll
// RUN: grep -v -e '^!' -e '^source_filename' -e '^; ModuleID' %t/direct.ll | sed -e 's/,* !dbg ![0-9]*//g' -e 's/#dbg_.*//' > %t/direct.stripped
// RUN: grep -v -e '^!' -e '^source_filename' -e '^; ModuleID' %t/pch.ll | sed -e 's/,* !dbg ![0-9]*//g' -e 's/#dbg_.*//' > %t/pch.stripped
// RUN: diff %t/direct.stripped %t/pch.stripped
// RUN: FileCheck %s < %t/pch.ll

#ifndef PCH
#include "all-features.h"
#endif
#feature on safety

// CHECK-LABEL: define {{.*}} @_Z8slice_atIiET_U6borrowKu15__safecxx_sliceIS0_Em(
// CHECK: slice.inbounds
// CHECK-LABEL: define {{.*}} @_Z8quotientIiET_S0_S0_(
// CHECK: call void @__safecxx_panic

int main() safe {
  int s = 0;
  s += use_cell(1);
  s += relocate(1, 2);
  int a = 1, b = 2;
  s += *pick(^const a, ^const b, true);
  s += read_borrow(3);
  Maybe<int> m = .some(4);
  s += unwrap_or(m, 0);
  (int, double) t = swap_tuple((1.5, 2));
  s += t.0;
  s += tuple_sum((1, 2, 3));
  [int; 3] arr {1, 2, 3};
  s += first(arr);
  const [int; dyn]^ sl = ^const arr;
  s += (int)slice_len(sl);
  s += slice_at(sl, 1);
  unsafe { s += slice_unchecked(sl, 2); }
  s += quotient(s, 2);
  Cell<int> c { 5 };
  s += show_it(^const c);
  int x = 6;
  unsafe { s += deref_unsafe<int>(&x); }
  Holder<int> h { 7 };
  s += h.t;
  cond_safe<true>();
  unsafe { s += in_block(&x); }
  static_assert(is_send_v<int>);
  return s;
}
