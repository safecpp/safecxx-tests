// Translated from rust-lang/rust library/alloctests/tests/boxed.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 1 of the file's 7 tests is translated. Not translated:
//   - allocator parameters and zero-sized allocations:
//     try_clone_from_ref_in_zero_sized_type_skips_allocation,
//     uninitialized_zero_size_box.
//   - boxed slices and clone_from: box_clone_and_clone_from_equivalence,
//     box_clone_from_ptr_stability.
//   - unwinding: panic_no_leak.
//   - Pin and dyn coercion: pin_coerce_unsized_box.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void box_deref_lval() safe {
  std2::box<std2::cell<int>> x(std2::cell<int>(5));
  x->set(1000);
  CHECK_EQ(x->get(), 1000);
}

int main() safe {
  box_deref_lval();
  return 0;
}
