// Translated from rust-lang/rust library/std/src/collections/hash/set/tests.rs
// at commit 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 2 of the file's 25 tests are translated. Not translated:
//   - std2::unordered_set has no such function (set relations and
//     operations, ==, formatting, replace, extend, from an array):
//     test_disjoint, test_subset_and_superset, test_intersection,
//     test_difference, test_symmetric_difference, test_union, test_eq,
//     test_show, test_replace, test_extend_ref, from_array
//   - capacity guarantees std2 does not make: test_zero_capacities
//   - iterator adaptors, collect, Drain, retain, extract_if, consuming
//     iteration: test_from_iter, test_move_iter, test_trivial_drain,
//     test_drain, test_retain, test_extract_if_empty,
//     test_extract_if_consuming_nothing, test_extract_if_consuming_all
//   - unwinding: test_extract_if_drop_panic_leak,
//     test_extract_if_pred_panic_leak
//   - const evaluation: const_with_hasher
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void test_iterate() safe {
  std2::unordered_set<unsigned> a{};
  for (unsigned i = 0; i < 32; ++i) {
    CHECK(mut a.insert(i));
  }
  unsigned observed = 0;
  auto it = a.iter();
  for (;;) {
    auto k = mut it.next();
    if (k.is_none()) break;
    observed |= 1u << *(rel k).or_panic();
  }
  CHECK_EQ(observed, 0xFFFFFFFFu);
}

// The original's key is an Arc<i32>, which compares and hashes by the value
// it points to. std2::arc has no == or hash of its own, so they are given
// here.
struct shared_int {
  std2::arc<int> value;

  explicit shared_int(std2::arc<int> v) safe : value(rel v) { }
  shared_int(shared_int const^ rhs) safe : value(cpy rhs->value) { }

  bool operator==(self const^, shared_int const^ rhs) safe { return *self->value == *rhs->value; }
};

template<>
struct std2::hash<shared_int> {
  std::size_t operator()(self, const shared_int^ s) noexcept safe {
    return std2::hash<int>()(*s->value);
  }
};

// Arc::ptr_eq: whether two arcs share one value.
bool ptr_eq(const std2::arc<int>^ a, const std2::arc<int>^ b) safe {
  const int^ x = **a;
  const int^ y = **b;
  return addr *x == addr *y;
}

void test_insert_does_not_overwrite_the_value() safe {
  shared_int first_value(std2::arc<int>(17));
  shared_int second_value(std2::arc<int>(17));

  std2::unordered_set<shared_int> set{};
  bool inserted = mut set.insert(cpy first_value);
  CHECK(inserted);

  inserted = mut set.insert(rel second_value);
  CHECK(!inserted);

  // Insert must not overwrite the value, so the contained value pointer
  // must be the same as first value pointer we inserted
  auto it = set.iter();
  CHECK(ptr_eq(^const mut it.next().or_panic()->value, ^const first_value.value));
}

int main() safe {
  test_iterate();
  test_insert_does_not_overwrite_the_value();
  return 0;
}
