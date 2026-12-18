// Translated from rust-lang/rust library/alloctests/tests/vec.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 27 of the file's 165 tests are translated here and 9 more, the ones that
// must panic, in vec.panic.cpp. The numbers below are approximate. Not
// translated:
//   - std2::vector has no such function (67): drain, splice, extract_if,
//     split_off, swap_remove, extend and extend_from_within, dedup_by and
//     dedup_by_key, retain_mut, try_reserve, reserve_exact, into_boxed_slice,
//     pop_if, peek_mut, split_at_mut, clone_from, from_iter and collect, the
//     conversions from Cow and arrays, comparison of a vector with a slice
//     or an array, Debug formatting.
//   - tests of iterator adaptors and of into_iter beyond a plain loop (22):
//     rev, zip, partition, count, advance_by, next_chunk, as_slice, clone,
//     the in-place collect specializations.
//   - tests of unwinding (15): a panic in a predicate, a destructor or a
//     clone, then a check of what was dropped. std2 panics abort.
//   - zero-sized element types (9): std2 has no type of size zero.
//   - allocator, const-evaluation and raw-pointer internals (10).
//   - test_push_growth_strategy and the capacity assertions it makes: the
//     growth sequence is not part of std2's interface (it starts at 1, not
//     at 4 or 8).
//   - test_vec_dedup and test_vec_dedup_long: their expected values come
//     from partition_dedup, which std2 doesn't have.
// Rust's extend takes anything iterable. In test_extend, extending by a
// range of integers is a loop of push_back and extending by a vector is
// append; its zero-sized part is left out. vec![x; n] in
// test_vec_macro_repeat is resize(n, x).
// Where std2 spells an operation differently the std2 spelling is used and
// the checked values are kept: extend_from_slice is append_range, a range
// subscript is subslice, Box<i32> elements are a counted element type.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

bool eq(const std2::vector<int>^ v, std2::vector<int> want) safe {
  return *v == want;
}

bool slice_eq(const [int; dyn]^ s, std2::vector<int> want) safe {
  if ((*s)~length != want.size()) return false;
  for (std::size_t i = 0; i < want.size(); ++i)
    if (s[i] != want[i]) return false;
  return true;
}

void test_small_vec_struct() safe {
  CHECK_EQ(sizeof(std2::vector<unsigned char>), sizeof(std::size_t) * 3);
}

struct TwoVec {
  std2::vector<unit::counted> x;
  std2::vector<unit::counted> y;
};

void test_double_drop() safe {
  {
    TwoVec tv { std2::vector<unit::counted> { }, std2::vector<unit::counted> { } };
    mut tv.x.push_back(unit::counted(1));
    mut tv.y.push_back(unit::counted(2));
    CHECK_EQ(unit::live(), 2);

    // Dropping one member leaves the other to be dropped with tv, once.
    drp tv.x;
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

void test_reserve() safe {
  std2::vector<int> v { };
  CHECK_EQ(v.capacity(), 0u);

  mut v.reserve(2);
  CHECK(v.capacity() >= 2u);

  for (int i = 0; i < 16; ++i) mut v.push_back(i);

  CHECK(v.capacity() >= 16u);
  // Rust's reserve(n) asks for room for n more elements; std2's, as
  // std::vector's, for a total of n.
  mut v.reserve(v.size() + 16);
  CHECK(v.capacity() >= 32u);

  mut v.push_back(16);

  mut v.reserve(v.size() + 16);
  CHECK(v.capacity() >= 33u);
}

void test_indexing() safe {
  std2::vector<long> v { 10, 20 };
  CHECK_EQ(v[0], 10);
  CHECK_EQ(v[1], 20);
  std::size_t x = 0;
  CHECK_EQ(v[x], 10);
  CHECK_EQ(v[x + 1], 20);
  x = x + 1;
  CHECK_EQ(v[x], 20);
  CHECK_EQ(v[x - 1], 10);
}

void test_push() safe {
  std2::vector<int> v { };
  mut v.push_back(1);
  CHECK(eq(v, std2::vector<int> { 1 }));
  mut v.push_back(2);
  CHECK(eq(v, std2::vector<int> { 1, 2 }));
  mut v.push_back(3);
  CHECK(eq(v, std2::vector<int> { 1, 2, 3 }));
}

void test_extend_from_slice() safe {
  std2::vector<int> a { 1, 2, 3, 4, 5 };
  std2::vector<int> b { 6, 7, 8, 9, 0 };

  std2::vector<int> v = rel a;

  mut v.append_range(b.slice());

  CHECK(eq(v, std2::vector<int> { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 }));
}

void test_slice_from_ref() safe {
  std2::vector<int> values { 1, 2, 3, 4, 5 };
  const [int; dyn]^ slice = std2::subslice(values.slice(), 1, 3);

  CHECK(slice_eq(slice, std2::vector<int> { 2, 3 }));
}

void test_slice_from_mut() safe {
  std2::vector<int> values { 1, 2, 3, 4, 5 };
  {
    [int; dyn]^ slice = std2::subslice(mut values.slice(), 2, 5);
    CHECK(slice_eq(slice, std2::vector<int> { 3, 4, 5 }));
    for (int^ p : std2::slice_iterator<int>(slice)) *p += 2;
  }

  CHECK(eq(values, std2::vector<int> { 1, 2, 5, 6, 7 }));
}

void test_slice_to_mut() safe {
  std2::vector<int> values { 1, 2, 3, 4, 5 };
  {
    [int; dyn]^ slice = std2::subslice(mut values.slice(), 0, 2);
    CHECK(slice_eq(slice, std2::vector<int> { 1, 2 }));
    for (int^ p : std2::slice_iterator<int>(slice)) *p += 1;
  }

  CHECK(eq(values, std2::vector<int> { 2, 3, 3, 4, 5 }));
}

void test_clone() safe {
  std2::vector<int> v { };
  std2::vector<int> w { 1, 2, 3 };

  CHECK(v == cpy v);

  std2::vector<int> z = cpy w;
  CHECK(w == z);
  // they should be disjoint in memory.
  CHECK(w.data() != z.data());
}

void test_retain() safe {
  std2::vector<int> vec { 1, 2, 3, 4 };
  mut vec.retain([](const int^ x) safe { return *x % 2 == 0; });
  CHECK(eq(vec, std2::vector<int> { 2, 4 }));
}

void test_retain_predicate_order() safe {
  for (int round = 0; round < 2; ++round) {
    bool to_keep = round == 0;
    std2::cell<int> number_of_executions(0);
    std2::vector<int> vec { 1, 2, 3, 4 };
    std2::cell<int> next_expected(1);
    const std2::cell<int>^ executions = ^const number_of_executions;
    const std2::cell<int>^ expected = ^const next_expected;
    mut vec.retain([executions, expected, to_keep](const int^ x) safe {
      CHECK_EQ(expected.get(), *x);
      expected.set(expected.get() + 1);
      executions.set(executions.get() + 1);
      return to_keep;
    });
    CHECK_EQ(number_of_executions.get(), 4);
  }
}

void dedup_case(std2::vector<int> a, std2::vector<int> b) safe {
  std2::vector<int> v = rel a;
  mut v.dedup();
  CHECK(v == b);
}

void test_dedup() safe {
  dedup_case(std2::vector<int> { }, std2::vector<int> { });
  dedup_case(std2::vector<int> { 1 }, std2::vector<int> { 1 });
  dedup_case(std2::vector<int> { 1, 1 }, std2::vector<int> { 1 });
  dedup_case(std2::vector<int> { 1, 2, 3 }, std2::vector<int> { 1, 2, 3 });
  dedup_case(std2::vector<int> { 1, 1, 2, 3 }, std2::vector<int> { 1, 2, 3 });
  dedup_case(std2::vector<int> { 1, 2, 2, 3 }, std2::vector<int> { 1, 2, 3 });
  dedup_case(std2::vector<int> { 1, 2, 3, 3 }, std2::vector<int> { 1, 2, 3 });
  dedup_case(std2::vector<int> { 1, 1, 2, 2, 2, 3, 3 }, std2::vector<int> { 1, 2, 3 });
}

// The original's elements are Box<i32>, to let a leak or a double free
// show; here they are counted, and the sanitizer watches the buffer.
void test_dedup_unique() safe {
  {
    std2::vector<unit::counted> v0 { unit::counted(1), unit::counted(1), unit::counted(2), unit::counted(3) };
    mut v0.dedup();
    std2::vector<unit::counted> v1 { unit::counted(1), unit::counted(2), unit::counted(2), unit::counted(3) };
    mut v1.dedup();
    std2::vector<unit::counted> v2 { unit::counted(1), unit::counted(2), unit::counted(3), unit::counted(3) };
    mut v2.dedup();
    CHECK_EQ(unit::live(), 9);
  }
  CHECK_EQ(unit::live(), 0);
}

void test_cmp() safe {
  [int; 5] array { 1, 2, 3, 4, 5 };
  const [int; dyn]^ x = ^const array;
  CHECK(slice_eq(std2::subslice(x, 0, 5), std2::vector<int> { 1, 2, 3, 4, 5 }));
  CHECK(slice_eq(std2::subslice(x, 2, 5), std2::vector<int> { 3, 4, 5 }));
  CHECK(slice_eq(std2::subslice(x, 0, 3), std2::vector<int> { 1, 2, 3 }));
  CHECK(slice_eq(std2::subslice(x, 1, 4), std2::vector<int> { 2, 3, 4 }));

  std2::vector<int> v { 1, 2, 3, 4, 5 };
  CHECK(slice_eq(std2::subslice(v.slice(), 0, 5), std2::vector<int> { 1, 2, 3, 4, 5 }));
  CHECK(slice_eq(std2::subslice(v.slice(), 2, 5), std2::vector<int> { 3, 4, 5 }));
  CHECK(slice_eq(std2::subslice(v.slice(), 0, 3), std2::vector<int> { 1, 2, 3 }));
  CHECK(slice_eq(std2::subslice(v.slice(), 1, 4), std2::vector<int> { 2, 3, 4 }));
}

void test_vec_truncate_drop() safe {
  std2::vector<unit::counted> v { unit::counted(1), unit::counted(2), unit::counted(3), unit::counted(4), unit::counted(5) };

  CHECK_EQ(unit::live(), 5);
  mut v.truncate(3);
  CHECK_EQ(unit::live(), 3);
  mut v.truncate(0);
  CHECK_EQ(unit::live(), 0);
}

void test_index() safe {
  std2::vector<int> vec { 1, 2, 3 };
  CHECK(vec[1] == 2);
}

void test_move_items() safe {
  std2::vector<int> vec { 1, 2, 3 };
  std2::vector<int> vec2 { };
  for (int i : rel vec) mut vec2.push_back(i);
  CHECK(eq(vec2, std2::vector<int> { 1, 2, 3 }));
}

// Rust's append empties the other vector and leaves it usable; std2's takes
// the other vector by value, so there is nothing left to compare with [].
void test_append() safe {
  std2::vector<int> vec { 1, 2, 3 };
  std2::vector<int> vec2 { 4, 5, 6 };
  mut vec.append(rel vec2);
  CHECK(eq(vec, std2::vector<int> { 1, 2, 3, 4, 5, 6 }));
}

void test_vec_dedup_empty() safe {
  std2::vector<int> vec { };

  mut vec.dedup();

  CHECK(eq(vec, std2::vector<int> { }));
}

void test_vec_dedup_one() safe {
  std2::vector<int> vec { 12 };

  mut vec.dedup();

  CHECK(eq(vec, std2::vector<int> { 12 }));
}

void test_vec_dedup_multiple_ident() safe {
  std2::vector<int> vec { 12, 12, 12, 12, 12, 11, 11, 11, 11, 11, 11 };

  mut vec.dedup();

  CHECK(eq(vec, std2::vector<int> { 12, 11 }));
}

// Equal when the first members are; the second tells the elements apart.
struct Foo {
  int first;
  int second;
  bool operator==(self const^, Foo const^ other) safe { return self->first == other->first; }
};

void test_vec_dedup_partialeq() safe {
  std2::vector<Foo> vec { Foo{0, 1}, Foo{0, 5}, Foo{1, 7}, Foo{1, 9} };

  mut vec.dedup();
  CHECK_EQ(vec.size(), 2u);
  CHECK_EQ(vec[0].first, 0);
  CHECK_EQ(vec[0].second, 1);
  CHECK_EQ(vec[1].first, 1);
  CHECK_EQ(vec[1].second, 7);
}

void test_vec_dedup_long_boxed() safe {
  {
    std::size_t lengths[7] { 9, 10, 16, 17, 24, 25, 33 };
    for (std::size_t len : lengths) {
      for (std::size_t dup_at = 1; dup_at < len; ++dup_at) {
        std2::vector<unit::counted> v { };
        for (std::size_t i = 0; i < len; ++i) mut v.push_back(unit::counted((int)i));
        mut v[dup_at] = unit::counted(v[dup_at - 1].value);
        std2::vector<int> expected { };
        for (std::size_t x = 0; x < len; ++x)
          if (x != dup_at) mut expected.push_back((int)x);
        mut v.dedup();
        std2::vector<int> got { };
        for (const unit::counted^ b : v) mut got.push_back(b->value);
        CHECK(got == expected);
      }
    }
  }
  CHECK_EQ(unit::live(), 0);
}

// The original also calls get and shrink_to with usize::MAX, which std2
// doesn't have; truncate is the part that maps.
void max_dont_panic() safe {
  std2::vector<int> v { 0 };
  mut v.truncate(static_cast<std::size_t>(-1));
  CHECK_EQ(v.size(), 1u);
}

void test_extend() safe {
  std2::vector<int> v { };
  std2::vector<int> w { };

  mut v.append(cpy w);
  CHECK(eq(v, std2::vector<int> { }));

  for (int i = 0; i < 3; ++i) mut v.push_back(i);
  for (int i = 0; i < 3; ++i) mut w.push_back(i);

  CHECK(v == w);

  for (int i = 3; i < 10; ++i) mut v.push_back(i);
  for (int i = 3; i < 10; ++i) mut w.push_back(i);

  CHECK(v == w);

  mut v.append(cpy w);
  CHECK_EQ(v.size(), 2 * w.size());
  for (std::size_t i = 0; i < v.size(); ++i) CHECK_EQ(v[i], w[i % w.size()]);

  // Double drop
  {
    std2::vector<unit::counted> x { };
    std2::vector<unit::counted> y { };
    mut y.push_back(unit::counted(1));
    mut x.append(rel y);
    CHECK_EQ(unit::live(), 1);
  }
  CHECK_EQ(unit::live(), 0);
}

template<class T>
std2::vector<T> repeated(T value, std::size_t n) safe {
  std2::vector<T> v { };
  mut v.resize(n, rel value);
  return rel v;
}

void test_vec_macro_repeat() safe {
  CHECK(eq(repeated(1, 3), std2::vector<int> { 1, 1, 1 }));
  CHECK(eq(repeated(1, 2), std2::vector<int> { 1, 1 }));
  CHECK(eq(repeated(1, 1), std2::vector<int> { 1 }));
  CHECK(eq(repeated(1, 0), std2::vector<int> { }));

  // from_elem syntax (see RFC 832)
  {
    std2::vector<unit::counted> boxes = repeated(unit::counted(1), 3);
    CHECK_EQ(boxes.size(), 3u);
    for (std::size_t i = 0; i < 3; ++i) CHECK_EQ(boxes[i].value, 1);
    CHECK_EQ(unit::live(), 3);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  test_small_vec_struct();
  test_double_drop();
  test_reserve();
  test_indexing();
  test_push();
  test_extend_from_slice();
  test_slice_from_ref();
  test_slice_from_mut();
  test_slice_to_mut();
  test_clone();
  test_retain();
  test_retain_predicate_order();
  test_dedup();
  test_dedup_unique();
  test_cmp();
  test_vec_truncate_drop();
  test_index();
  test_move_items();
  test_append();
  test_vec_dedup_empty();
  test_vec_dedup_one();
  test_vec_dedup_multiple_ident();
  test_vec_dedup_partialeq();
  test_vec_dedup_long_boxed();
  max_dont_panic();
  test_extend();
  test_vec_macro_repeat();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
