// Translated from rust-lang/rust library/alloctests/tests/vec_deque.rs at
// commit 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 14 of the file's 126 tests are translated: 13 here and 1 that panics in
// vec_deque.panic.cpp. Not translated:
//   - std2::deque has no such function (get, get_mut, swap, contains,
//     as_slices, pop_front_if / pop_back_if, range, resize, truncate,
//     rotate, binary search, append, extend, prepend, splice): test_pop_if,
//     test_pop_if_empty, test_pop_if_mutates, test_range_start_overflow,
//     test_range_end_overflow, test_swap, test_get, test_get_mut,
//     test_as_slices, test_as_mut_slices, test_append,
//     test_append_permutations, test_append_double_drop,
//     test_append_zst_capacity_overflow, test_extend_ref, test_contains,
//     test_rotate_nop, test_rotate_left_parts, test_rotate_right_parts,
//     test_rotate_left_random, test_rotate_right_random, test_binary_search,
//     test_binary_search_by, test_binary_search_by_key, test_partition_point,
//     test_from_zero_sized_vec, test_extend_from_within,
//     test_extend_from_within_clone, test_prepend_from_within,
//     test_prepend_from_within_clone, test_extend_and_prepend_from_within,
//     test_extend_front and its three specialization tests, the ten
//     test_splice* tests, the truncate_to_range* tests other than the leak
//     one,
//     issue_162452_vec_deque_from_empty_vec_into_iter
//   - iterators and iterator adaptors, Drain, retain: test_iter,
//     test_rev_iter, test_mut_rev_iter_wrap, test_mut_iter,
//     test_mut_rev_iter, test_into_iter, test_drain, test_from_iter,
//     test_is_empty, the eleven test_try_fold* / test_try_rfold* tests,
//     test_retain, test_retain_empty, test_retain_matches_filter,
//     test_retain_head_positions, test_retain_zst_wrapping_head,
//     test_retain_predicate_order, test_retain_back,
//     test_collect_from_into_iter_keeps_allocation
//   - ==, ordering, hashing and formatting of a deque: test_eq,
//     test_partial_eq_array, test_hash, test_hash_after_rotation,
//     test_eq_after_rotation, test_ord, test_show
//   - capacity guarantees std2 does not make (with_capacity, reserve,
//     try_reserve, capacity): test_with_capacity,
//     test_with_capacity_non_power_two, test_reserve_exact, test_reserve,
//     test_reserve_grow, test_reserve_exact_2, test_try_with_capacity,
//     test_try_reserve, test_try_reserve_exact,
//     test_resize_keeps_reserved_space_from_item
//   - unwinding or catch_unwind (std2 panics abort): test_drop_panic,
//     test_retain_pred_panic_counted, test_retain_drop_panic_counted,
//     test_retain_pred_panic_with_hole, test_retain_pred_panic_no_hole,
//     test_retain_drop_panic, truncate_leak, retain_back_leak,
//     test_drain_leak, test_extend_from_within_clone_panic,
//     test_prepend_from_within_clone_panic, truncate_to_range_leak
// Two tests are translated in part, as their comments say: test_front and
// test_zero_sized_push.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

std2::optional<int> some(int v) safe { return .some(v); }

void test_simple() safe {
  std2::deque<int> d{};
  CHECK_EQ(d.size(), 0u);
  mut d.push_front(17);
  mut d.push_front(42);
  mut d.push_back(137);
  CHECK_EQ(d.size(), 3u);
  mut d.push_back(137);
  CHECK_EQ(d.size(), 4u);
  CHECK_EQ(*d.front(), 42);
  CHECK_EQ(*d.back(), 137);
  std2::optional<int> i = mut d.pop_front();
  CHECK(i == some(42));
  i = mut d.pop_back();
  CHECK(i == some(137));
  i = mut d.pop_back();
  CHECK(i == some(137));
  i = mut d.pop_back();
  CHECK(i == some(17));
  CHECK_EQ(d.size(), 0u);
  mut d.push_back(3);
  CHECK_EQ(d.size(), 1u);
  mut d.push_front(2);
  CHECK_EQ(d.size(), 2u);
  mut d.push_back(4);
  CHECK_EQ(d.size(), 3u);
  mut d.push_front(1);
  CHECK_EQ(d.size(), 4u);
  CHECK_EQ(d[0], 1);
  CHECK_EQ(d[1], 2);
  CHECK_EQ(d[2], 3);
  CHECK_EQ(d[3], 4);
}

template<class T>
void test_parameterized(T a, T b, T c, T d) safe {
  std2::deque<T> deq{};
  CHECK_EQ(deq.size(), 0u);
  mut deq.push_front(cpy a);
  mut deq.push_front(cpy b);
  mut deq.push_back(cpy c);
  CHECK_EQ(deq.size(), 3u);
  mut deq.push_back(cpy d);
  CHECK_EQ(deq.size(), 4u);
  CHECK(cpy *deq.front() == cpy b);
  CHECK(cpy *deq.back() == cpy d);
  CHECK(mut deq.pop_front().or_panic() == cpy b);
  CHECK(mut deq.pop_back().or_panic() == cpy d);
  CHECK(mut deq.pop_back().or_panic() == cpy c);
  CHECK(mut deq.pop_back().or_panic() == cpy a);
  CHECK_EQ(deq.size(), 0u);
  mut deq.push_back(cpy c);
  CHECK_EQ(deq.size(), 1u);
  mut deq.push_front(cpy b);
  CHECK_EQ(deq.size(), 2u);
  mut deq.push_back(cpy d);
  CHECK_EQ(deq.size(), 3u);
  mut deq.push_front(cpy a);
  CHECK_EQ(deq.size(), 4u);
  CHECK(cpy deq[0] == cpy a);
  CHECK(cpy deq[1] == cpy b);
  CHECK(cpy deq[2] == cpy c);
  CHECK(cpy deq[3] == cpy d);
}

void test_push_front_grow() safe {
  {
    std2::deque<int> deq{};
    for (int i = 0; i < 66; ++i) {
      mut deq.push_front(i);
    }
    CHECK_EQ(deq.size(), 66u);

    for (int i = 0; i < 66; ++i) {
      CHECK_EQ(deq[(std::size_t)i], 65 - i);
    }
  }

  std2::deque<int> deq{};
  for (int i = 0; i < 66; ++i) {
    mut deq.push_back(i);
  }

  for (int i = 0; i < 66; ++i) {
    CHECK_EQ(deq[(std::size_t)i], i);
  }
}

void test_index() safe {
  std2::deque<int> deq{};
  for (int i = 1; i < 4; ++i) {
    mut deq.push_front(i);
  }
  CHECK_EQ(deq[1], 2);
}

choice Taggy {
  One(int),
  Two(int, int),
  Three(int, int, int);

  bool operator==(self const^, Taggy const^ rhs) safe {
    return match(*self) -> bool {
      .One(a) => match(*rhs) -> bool { .One(x) => a == x; _ => false; };
      .Two([a, b]) => match(*rhs) -> bool { .Two([x, y]) => a == x && b == y; _ => false; };
      .Three([a, b, c]) => match(*rhs) -> bool { .Three([x, y, z]) => a == x && b == y && c == z; _ => false; };
    };
  }
};

template<class T>
choice Taggypar {
  Onepar(T),
  Twopar(T, T),
  Threepar(T, T, T);

  bool operator==(self const^, Taggypar const^ rhs) safe {
    return match(*self) -> bool {
      .Onepar(a) => match(*rhs) -> bool { .Onepar(x) => a == x; _ => false; };
      .Twopar([a, b]) => match(*rhs) -> bool { .Twopar([x, y]) => a == x && b == y; _ => false; };
      .Threepar([a, b, c]) => match(*rhs) -> bool { .Threepar([x, y, z]) => a == x && b == y && c == z; _ => false; };
    };
  }
};

struct RecCy {
  int x;
  int y;
  Taggy t;

  bool operator==(self const^, RecCy const^ rhs) safe {
    return self->x == rhs->x && self->y == rhs->y && self->t == rhs->t;
  }
};

void test_param_int() safe {
  test_parameterized<int>(5, 72, 64, 175);
}

void test_param_taggy() safe {
  test_parameterized<Taggy>(.One(1), .Two((1, 2)), .Three((1, 2, 3)), .Two((17, 42)));
}

void test_param_taggypar() safe {
  test_parameterized<Taggypar<int>>(.Onepar(1), .Twopar((1, 2)), .Threepar((1, 2, 3)), .Twopar((17, 42)));
}

void test_param_reccy() safe {
  RecCy reccy1{1, 2, Taggy::One(1)};
  RecCy reccy2{345, 2, Taggy::Two((1, 2))};
  RecCy reccy3{1, 777, Taggy::Three((1, 2, 3))};
  RecCy reccy4{19, 252, Taggy::Two((17, 42))};
  test_parameterized<RecCy>(reccy1, reccy2, reccy3, reccy4);
}

void test_clone() safe {
  std2::deque<int> d{};
  mut d.push_front(17);
  mut d.push_front(42);
  mut d.push_back(137);
  mut d.push_back(137);
  CHECK_EQ(d.size(), 4u);
  std2::deque<int> e = cpy d;
  CHECK_EQ(e.size(), 4u);
  while (!d.empty()) {
    CHECK(mut d.pop_back() == mut e.pop_back());
  }
  CHECK_EQ(d.size(), 0u);
  CHECK_EQ(e.size(), 0u);
}

// The original's struct_with_counted_drop!(Elem, DROPS): an element that
// counts its drops.
struct Elem/(a) {
  const std2::cell<int>^/a drops;
  explicit Elem(const std2::cell<int>^/a drops) safe : drops(drops) { }
  ~Elem() safe { drops.set(drops.get() + 1); }
};

void test_drop() safe {
  std2::cell<int> DROPS(0);

  std2::deque<Elem> ring{};
  mut ring.push_back(Elem(^const DROPS));
  mut ring.push_front(Elem(^const DROPS));
  mut ring.push_back(Elem(^const DROPS));
  mut ring.push_front(Elem(^const DROPS));
  drp ring;

  CHECK_EQ(DROPS.get(), 4);
}

void test_drop_with_pop() safe {
  std2::cell<int> DROPS(0);

  std2::deque<Elem> ring{};
  mut ring.push_back(Elem(^const DROPS));
  mut ring.push_front(Elem(^const DROPS));
  mut ring.push_back(Elem(^const DROPS));
  mut ring.push_front(Elem(^const DROPS));

  {
    std2::optional<Elem> back = mut ring.pop_back();
    drp back;
    std2::optional<Elem> front = mut ring.pop_front();
    drp front;
  }
  CHECK_EQ(DROPS.get(), 2);

  drp ring;
  CHECK_EQ(DROPS.get(), 4);
}

void test_drop_clear() safe {
  std2::cell<int> DROPS(0);

  std2::deque<Elem> ring{};
  mut ring.push_back(Elem(^const DROPS));
  mut ring.push_front(Elem(^const DROPS));
  mut ring.push_back(Elem(^const DROPS));
  mut ring.push_front(Elem(^const DROPS));
  mut ring.clear();
  CHECK_EQ(DROPS.get(), 4);

  drp ring;
  CHECK_EQ(DROPS.get(), 4);
}

// In part: the original's last assertion is `ring.front() == None` on the
// emptied deque. std2's front() returns a borrow and panics on an empty
// deque (unit/deque.panic.cpp), so emptiness is checked with empty().
void test_front() safe {
  std2::deque<int> ring{};
  mut ring.push_back(10);
  mut ring.push_back(20);
  CHECK_EQ(*ring.front(), 10);
  mut ring.pop_front();
  CHECK_EQ(*ring.front(), 20);
  mut ring.pop_front();
  CHECK(ring.empty());
}

// In part: the original builds each deque with with_capacity(len) and
// asserts capacity() >= len and iter().count() == len; std2::deque has no
// capacity functions and no iterator, so those two assertions are left out.
void test_zero_sized_push() safe {
  const std::size_t N = 8;

  // Zero sized type
  struct Zst { };

  // Test that for all possible sequences of push_front / push_back,
  // we end up with a deque of the correct size

  for (std::size_t len = 0; len < N; ++len) {
    std2::deque<Zst> tester{};
    CHECK_EQ(tester.size(), 0u);
    for (std::size_t case_ = 0; case_ < (std::size_t(1) << len); ++case_) {
      CHECK_EQ(tester.size(), 0u);
      for (std::size_t bit = 0; bit < len; ++bit) {
        if ((case_ & (std::size_t(1) << bit)) != 0) {
          mut tester.push_front(Zst{});
        } else {
          mut tester.push_back(Zst{});
        }
      }
      CHECK_EQ(tester.size(), len);
      mut tester.clear();
    }
  }
}

int main() safe {
  test_simple();
  test_push_front_grow();
  test_index();
  test_param_int();
  test_param_taggy();
  test_param_taggypar();
  test_param_reccy();
  test_clone();
  test_drop();
  test_drop_with_pop();
  test_drop_clear();
  test_front();
  test_zero_sized_push();
  return 0;
}
