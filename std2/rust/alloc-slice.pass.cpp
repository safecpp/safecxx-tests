// Translated from rust-lang/rust library/alloctests/tests/slice.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 29 of the file's 108 tests are translated here and 4 more, which must
// panic, in alloc-slice.panic.cpp. Not translated:
//   - std2 has no such function (22): get and get_mut, split_first and
//     split_last, split_at_mut, swap_remove, concat and join, starts_with
//     and ends_with on slices, reserve_exact, from_fn, repeat, to_vec of a
//     boxed slice, Debug formatting, Default.
//   - iterator adaptors and the slice iterators std2 lacks (47): rev,
//     size_hint, as_slice, clone and is_empty of an iterator, split and
//     splitn and their mutable and reversed forms, windows, chunks, rchunks
//     and their exact and mutable forms, chunk_by, the in-place collect.
//   - tests of unwinding (1), of zero-sized elements (2), of allocation
//     overflow through the vec! macro (2), and of slice patterns, a language
//     feature (1).
// Rust's first, last and pop give an Option. std2::vector has front and
// back, which panic on an empty vector (covered in the unit tests), so the
// None assertions of test_first, test_last and their _mut forms are left
// out and the others kept. binary_search gives a position or nothing in
// Rust; here it is std2::binary_search for whether, and std2::lower_bound
// for where. rotate_left(k) is std2::rotate(s, k) and rotate_right(k) is
// std2::rotate(s, length - k).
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

// The integers [from, to), in order.
std2::vector<int> range(int from, int to) safe {
  std2::vector<int> v { };
  for (int i = from; i < to; ++i) mut v.push_back(i);
  return rel v;
}

// (a..b).chain(c..d)
std2::vector<int> chain(int a, int b, int c, int d) safe {
  std2::vector<int> v = range(a, b);
  mut v.append(range(c, d));
  return rel v;
}

bool is_odd(const int^ n) safe { return *n % 2 == 1; }

void test_is_empty() safe {
  std2::vector<int> xs { };
  CHECK(xs.empty());
  CHECK(!std2::vector<int> { 0 }.empty());
}

void test_first() safe {
  std2::vector<int> a { 11 };
  CHECK_EQ(*a.front(), 11);
  a = std2::vector<int> { 11, 12 };
  CHECK_EQ(*a.front(), 11);
}

void test_first_mut() safe {
  std2::vector<int> a { 11 };
  CHECK_EQ(*mut a.front(), 11);
  a = std2::vector<int> { 11, 12 };
  CHECK_EQ(*mut a.front(), 11);
}

void test_last() safe {
  std2::vector<int> a { 11 };
  CHECK_EQ(*a.back(), 11);
  a = std2::vector<int> { 11, 12 };
  CHECK_EQ(*a.back(), 12);
}

void test_last_mut() safe {
  std2::vector<int> a { 11 };
  CHECK_EQ(*mut a.back(), 11);
  a = std2::vector<int> { 11, 12 };
  CHECK_EQ(*mut a.back(), 12);
}

// to_vec of a range of a slice: a new vector with copies of those elements.
std2::vector<int> to_vec(const [int; dyn]^ s) safe {
  std2::vector<int> v { };
  mut v.append_range(s);
  return rel v;
}

void test_slice() safe {
  // Test fixed length vector.
  [int; 4] vec_fixed { 1, 2, 3, 4 };
  const [int; dyn]^ fixed = ^const vec_fixed;
  std2::vector<int> v_a = to_vec(std2::subslice(fixed, 1, vec_fixed~length));
  CHECK_EQ(v_a.size(), 3u);
  CHECK_EQ(v_a[0], 2);
  CHECK_EQ(v_a[1], 3);
  CHECK_EQ(v_a[2], 4);

  // Test on stack.
  [int; 3] stack { 1, 2, 3 };
  const [int; dyn]^ vec_stack = ^const stack;
  std2::vector<int> v_b = to_vec(std2::subslice(vec_stack, 1, 3));
  CHECK_EQ(v_b.size(), 2u);
  CHECK_EQ(v_b[0], 2);
  CHECK_EQ(v_b[1], 3);

  // Test on the heap.
  std2::vector<int> vec_unique { 1, 2, 3, 4, 5, 6 };
  std2::vector<int> v_d = to_vec(std2::subslice(vec_unique.slice(), 1, 6));
  CHECK_EQ(v_d.size(), 5u);
  CHECK_EQ(v_d[0], 2);
  CHECK_EQ(v_d[1], 3);
  CHECK_EQ(v_d[2], 4);
  CHECK_EQ(v_d[3], 5);
  CHECK_EQ(v_d[4], 6);
}

void test_slice_from() safe {
  std2::vector<int> storage { 1, 2, 3, 4 };
  const [int; dyn]^ vec = storage.slice();
  CHECK(slice_eq(std2::subslice(vec, 0, 4), std2::vector<int> { 1, 2, 3, 4 }));
  CHECK(slice_eq(std2::subslice(vec, 2, 4), std2::vector<int> { 3, 4 }));
  CHECK(slice_eq(std2::subslice(vec, 4, 4), std2::vector<int> { }));
}

void test_slice_to() safe {
  std2::vector<int> storage { 1, 2, 3, 4 };
  const [int; dyn]^ vec = storage.slice();
  CHECK(slice_eq(std2::subslice(vec, 0, 4), std2::vector<int> { 1, 2, 3, 4 }));
  CHECK(slice_eq(std2::subslice(vec, 0, 2), std2::vector<int> { 1, 2 }));
  CHECK(slice_eq(std2::subslice(vec, 0, 0), std2::vector<int> { }));
}

void test_pop() safe {
  std2::vector<int> v { 5 };
  std2::optional<int> e = mut v.pop_back();
  CHECK_EQ(v.size(), 0u);
  CHECK_EQ((rel e).or_panic(), 5);
  std2::optional<int> f = mut v.pop_back();
  CHECK(f.is_none());
  std2::optional<int> g = mut v.pop_back();
  CHECK(g.is_none());
}

void test_push() safe {
  // Test on-stack push().
  std2::vector<int> v { };
  mut v.push_back(1);
  CHECK_EQ(v.size(), 1u);
  CHECK_EQ(v[0], 1);

  // Test on-heap push().
  mut v.push_back(2);
  CHECK_EQ(v.size(), 2u);
  CHECK_EQ(v[0], 1);
  CHECK_EQ(v[1], 2);
}

// The original's elements are Box<i32>; here they are boxes too.
void test_truncate() safe {
  std2::vector<std2::box<int>> v { };
  mut v.push_back(std2::box<int>(6));
  mut v.push_back(std2::box<int>(5));
  mut v.push_back(std2::box<int>(4));
  mut v.truncate(1);
  CHECK_EQ(v.size(), 1u);
  CHECK_EQ(*v[0], 6);
  // If the elements weren't dropped properly, the sanitizer says so here.
}

void test_clear() safe {
  std2::vector<std2::box<int>> v { };
  mut v.push_back(std2::box<int>(6));
  mut v.push_back(std2::box<int>(5));
  mut v.push_back(std2::box<int>(4));
  mut v.clear();
  CHECK_EQ(v.size(), 0u);
  // If the elements weren't dropped properly, the sanitizer says so here.
}

void test_retain() safe {
  std2::vector<int> v { 1, 2, 3, 4, 5 };
  mut v.retain(is_odd);
  CHECK(eq(v, std2::vector<int> { 1, 3, 5 }));
}

// binary_search(&x).ok(): the position of x, or -1.
long search(std2::vector<int> v, int x) safe {
  if (!std2::binary_search(v.slice(), x)) return -1;
  return (long)std2::lower_bound(v.slice(), x);
}

bool found(std2::vector<int> v, int x) safe {
  return std2::binary_search(v.slice(), x);
}

void test_binary_search() safe {
  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 5), 4);
  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 4), 3);
  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 3), 2);
  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 2), 1);
  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 1), 0);

  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8, 10 }, 1), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8, 10 }, 5), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8, 10 }, 4), 1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8, 10 }, 10), 4);

  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8 }, 1), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8 }, 5), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8 }, 4), 1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6, 8 }, 8), 3);

  CHECK_EQ(search(std2::vector<int> { 2, 4, 6 }, 1), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6 }, 5), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6 }, 4), 1);
  CHECK_EQ(search(std2::vector<int> { 2, 4, 6 }, 6), 2);

  CHECK_EQ(search(std2::vector<int> { 2, 4 }, 1), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4 }, 5), -1);
  CHECK_EQ(search(std2::vector<int> { 2, 4 }, 2), 0);
  CHECK_EQ(search(std2::vector<int> { 2, 4 }, 4), 1);

  CHECK_EQ(search(std2::vector<int> { 2 }, 1), -1);
  CHECK_EQ(search(std2::vector<int> { 2 }, 5), -1);
  CHECK_EQ(search(std2::vector<int> { 2 }, 2), 0);

  CHECK_EQ(search(std2::vector<int> { }, 1), -1);
  CHECK_EQ(search(std2::vector<int> { }, 5), -1);

  CHECK(found(std2::vector<int> { 1, 1, 1, 1, 1 }, 1));
  CHECK(found(std2::vector<int> { 1, 1, 1, 1, 2 }, 1));
  CHECK(found(std2::vector<int> { 1, 1, 1, 2, 2 }, 1));
  CHECK(found(std2::vector<int> { 1, 1, 2, 2, 2 }, 1));
  CHECK_EQ(search(std2::vector<int> { 1, 2, 2, 2, 2 }, 1), 0);

  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 6), -1);
  CHECK_EQ(search(std2::vector<int> { 1, 2, 3, 4, 5 }, 0), -1);
}

template<class T>
void reverse_of_width() safe {
  std2::vector<T> v { };
  for (int i = -50; i < 51; ++i) mut v.push_back((T)i);
  std2::reverse(mut v.slice());
  std2::vector<T> want { };
  for (int i = 50; i > -51; --i) mut want.push_back((T)i);
  CHECK(v == want);
}

void test_reverse() safe {
  std2::vector<int> v { 10, 20 };
  CHECK_EQ(v[0], 10);
  CHECK_EQ(v[1], 20);
  std2::reverse(mut v.slice());
  CHECK_EQ(v[0], 20);
  CHECK_EQ(v[1], 10);

  std2::vector<int> v3 { };
  std2::reverse(mut v3.slice());
  CHECK(v3.empty());

  // check the 1-byte-types path
  reverse_of_width<signed char>();

  // check the 2-byte-types path
  reverse_of_width<short>();
}

void test_rotate_left() safe {
  std2::vector<int> expected = range(0, 13);

  // no-ops
  std2::vector<int> v = cpy expected;
  std2::rotate(mut v.slice(), 0);
  CHECK(v == expected);
  std2::rotate(mut v.slice(), expected.size());
  CHECK(v == expected);

  // happy path
  v = chain(5, 13, 0, 5);
  std2::rotate(mut v.slice(), 8);
  CHECK(v == expected);

  expected = range(0, 1000);

  // small rotations in large slice
  v = chain(2, 1000, 0, 2);
  std2::rotate(mut v.slice(), 998);
  CHECK(v == expected);
  v = chain(998, 1000, 0, 998);
  std2::rotate(mut v.slice(), 2);
  CHECK(v == expected);

  // non-small prime rotation, has a few rounds of swapping
  v = chain(389, 1000, 0, 389);
  std2::rotate(mut v.slice(), 1000 - 389);
  CHECK(v == expected);
}

void rotate_right(std2::vector<int>^ v, std::size_t k) safe {
  std::size_t mid = v.size() - k;
  std2::rotate(mut v.slice(), mid);
}

void test_rotate_right() safe {
  std2::vector<int> expected = range(0, 13);

  // no-ops
  std2::vector<int> v = cpy expected;
  rotate_right(^v, 0);
  CHECK(v == expected);
  rotate_right(^v, expected.size());
  CHECK(v == expected);

  // happy path
  v = chain(5, 13, 0, 5);
  rotate_right(^v, 5);
  CHECK(v == expected);

  expected = range(0, 1000);

  // small rotations in large slice
  v = chain(2, 1000, 0, 2);
  rotate_right(^v, 2);
  CHECK(v == expected);
  v = chain(998, 1000, 0, 998);
  rotate_right(^v, 998);
  CHECK(v == expected);

  // non-small prime rotation, has a few rounds of swapping
  v = chain(389, 1000, 0, 389);
  rotate_right(^v, 389);
  CHECK(v == expected);
}

void test_insert() safe {
  std2::vector<int> a { 1, 2, 4 };
  mut a.insert(2, 3);
  CHECK(eq(a, std2::vector<int> { 1, 2, 3, 4 }));

  a = std2::vector<int> { 1, 2, 3 };
  mut a.insert(0, 0);
  CHECK(eq(a, std2::vector<int> { 0, 1, 2, 3 }));

  a = std2::vector<int> { 1, 2, 3 };
  mut a.insert(3, 4);
  CHECK(eq(a, std2::vector<int> { 1, 2, 3, 4 }));

  a = std2::vector<int> { };
  mut a.insert(0, 1);
  CHECK(eq(a, std2::vector<int> { 1 }));
}

void test_remove() safe {
  std2::vector<int> a { 1, 2, 3, 4 };

  CHECK_EQ(mut a.remove(2), 3);
  CHECK(eq(a, std2::vector<int> { 1, 2, 4 }));

  CHECK_EQ(mut a.remove(2), 4);
  CHECK(eq(a, std2::vector<int> { 1, 2 }));

  CHECK_EQ(mut a.remove(0), 1);
  CHECK(eq(a, std2::vector<int> { 2 }));

  CHECK_EQ(mut a.remove(0), 2);
  CHECK(eq(a, std2::vector<int> { }));
}

void test_slice_2() safe {
  std2::vector<int> storage { 1, 2, 3, 4, 5 };
  const [int; dyn]^ v = std2::subslice(storage.slice(), 1, 3);
  CHECK_EQ((*v)~length, 2u);
  CHECK_EQ(v[0], 2);
  CHECK_EQ(v[1], 3);
}

// assert_order!(Greater / Less / Equal, a, b), on vectors.
template<class T>
void greater(std2::vector<T> a, std2::vector<T> b) safe {
  CHECK(b < a);
  CHECK(!(a < b));
  CHECK(a != b);
}

template<class T>
void less(std2::vector<T> a, std2::vector<T> b) safe {
  CHECK(a < b);
  CHECK(!(b < a));
  CHECK(a != b);
}

template<class T>
void equal(std2::vector<T> a, std2::vector<T> b) safe {
  CHECK(!(a < b));
  CHECK(!(b < a));
  CHECK(a == b);
}

template<class T>
void total_ord() safe {
  greater(std2::vector<T> { 1, 2, 3, 4 }, std2::vector<T> { 1, 2, 3 });
  less(std2::vector<T> { 1, 2, 3 }, std2::vector<T> { 1, 2, 3, 4 });
  equal(std2::vector<T> { 1, 2, 3, 6 }, std2::vector<T> { 1, 2, 3, 6 });
  less(std2::vector<T> { 1, 2, 3, 4, 5, 5, 5, 5 }, std2::vector<T> { 1, 2, 3, 4, 5, 6 });
  greater(std2::vector<T> { 2, 2 }, std2::vector<T> { 1, 2, 3, 4 });
}

void test_total_ord_u8() safe {
  total_ord<unsigned char>();
}

void test_total_ord_i32() safe {
  total_ord<int>();
}

// Without the size_hint assertions: std2's iterators have no size_hint.
void test_iterator() safe {
  std2::vector<int> xs { 1, 2, 5, 10, 11 };
  auto it = xs.iter();
  CHECK_EQ(*mut it.next().or_panic(), 1);
  CHECK_EQ(*mut it.next().or_panic(), 2);
  CHECK_EQ(*mut it.next().or_panic(), 5);
  CHECK_EQ(*mut it.next().or_panic(), 10);
  CHECK_EQ(*mut it.next().or_panic(), 11);
  CHECK(mut it.next().is_none());
}

void test_mut_iterator() safe {
  std2::vector<int> xs { 1, 2, 3, 4, 5 };
  for (int^ x : ^xs) *x += 1;
  CHECK(eq(xs, std2::vector<int> { 2, 3, 4, 5, 6 }));
}

// fold(0, |a, b| 10 * a + b), written as the loop it is.
void test_move_iterator() safe {
  std2::vector<std::size_t> xs { 1, 2, 3, 4, 5 };
  std::size_t a = 0;
  for (std::size_t b : rel xs) a = 10 * a + b;
  CHECK_EQ(a, 12345u);
}

void test_reverse_part() safe {
  std2::vector<int> values { 1, 2, 3, 4, 5 };
  std2::reverse(std2::subslice(mut values.slice(), 1, 4));
  CHECK(eq(values, std2::vector<int> { 1, 4, 3, 2, 5 }));
}

void test_shrink_to_fit() safe {
  std2::vector<int> xs { 0, 1, 2, 3 };
  for (int i = 4; i < 100; ++i) mut xs.push_back(i);
  CHECK_EQ(xs.capacity(), 128u);
  mut xs.shrink_to_fit();
  CHECK_EQ(xs.capacity(), 100u);
  CHECK(xs == range(0, 100));
}

void test_mut_last() safe {
  std2::vector<int> x { 1, 2, 3, 4, 5 };
  int^ h = mut x.back();
  CHECK_EQ(*h, 5);
}

void test_copy_from_slice() safe {
  std2::vector<int> src { 0, 1, 2, 3, 4, 5 };
  std2::vector<int> dst { 0, 0, 0, 0, 0, 0 };
  std2::copy(src.slice(), mut dst.slice());
  CHECK(src == dst);
}

int main() safe {
  test_is_empty();
  test_first();
  test_first_mut();
  test_last();
  test_last_mut();
  test_slice();
  test_slice_from();
  test_slice_to();
  test_pop();
  test_push();
  test_truncate();
  test_clear();
  test_retain();
  test_binary_search();
  test_reverse();
  test_rotate_left();
  test_rotate_right();
  test_insert();
  test_remove();
  test_slice_2();
  test_total_ord_u8();
  test_total_ord_i32();
  test_iterator();
  test_mut_iterator();
  test_move_iterator();
  test_reverse_part();
  test_shrink_to_fit();
  test_mut_last();
  test_copy_from_slice();
  return 0;
}
