// Translated from rust-lang/rust library/coretests/tests/slice.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 8 of the file's 159 tests are translated. Not translated:
//   - the chunks, rchunks, windows and array_windows iterators and their
//     exact and mutable forms (79 tests): std2 has none of them.
//   - iterator adaptors and iterator methods (14): advance_by, nth, last,
//     count, rposition, rfind, fold, the reference-consistency checks.
//   - std2 has no such function (51): partition_point, select_nth_unstable,
//     align_to, partition_dedup, copy_within, is_sorted, swap by index,
//     split_first_chunk and its relatives, split_once, get_disjoint_mut,
//     shift_left and shift_right, flatten, the range-indexing panic matrix,
//     split_ascii_whitespace, fill_with on uninitialized memory.
//   - const evaluation and raw-pointer constructors (4), Send/Sync of the
//     chunk iterators (1).
//   - test_binary_search_implementation_details and
//     test_binary_search_by_overflow: the first pins which of several equal
//     elements Rust's search reports, the second searches a slice of
//     usize::MAX zero-sized elements.
// Rust's binary_search gives Ok(position) or Err(where it would go); here
// that is std2::binary_search for which, and std2::lower_bound for the
// position, which for a missing value is where it would go. position() by
// equality is std2::find. rotate_left(k) is std2::rotate(s, k) and
// rotate_right(k) is std2::rotate(s, length - k). The last part of
// test_binary_search, on a slice of usize::MAX zero-sized elements, is left
// out.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

enum class Ordering { Less, Equal, Greater };

template<class T>
std2::vector<T> repeat(T value, std::size_t n) safe {
  std2::vector<T> v { };
  mut v.resize(n, value);
  return rel v;
}

void test_contains_bytewise_types() safe {
  std2::vector<bool> bools = repeat(false, 64);
  bool no = false;
  bool yes = true;
  CHECK(bools.contains(no));
  CHECK(!bools.contains(yes));
  mut bools[31] = true;
  CHECK(bools.contains(yes));

  unsigned char one = 1;
  unsigned char two = 2;
  unsigned char three = 3;
  std2::vector<unsigned char> nonzeros = repeat(one, 64);
  mut nonzeros[31] = two;
  CHECK(nonzeros.contains(one));
  CHECK(nonzeros.contains(two));
  CHECK(!nonzeros.contains(three));

  std2::vector<std2::optional<unsigned char>> optional_nonzeros =
      repeat(std2::optional<unsigned char>(.some(one)), 64);
  mut optional_nonzeros[31] = .none;
  std2::optional<unsigned char> some_one = .some(one);
  std2::optional<unsigned char> some_two = .some(two);
  std2::optional<unsigned char> none = .none;
  CHECK(optional_nonzeros.contains(some_one));
  CHECK(optional_nonzeros.contains(none));
  CHECK(!optional_nonzeros.contains(some_two));

  signed char minus_one = -1;
  signed char signed_one = 1;
  signed char signed_two = 2;
  std2::vector<signed char> signed_nonzeros = repeat(minus_one, 64);
  mut signed_nonzeros[31] = signed_one;
  CHECK(signed_nonzeros.contains(minus_one));
  CHECK(signed_nonzeros.contains(signed_one));
  CHECK(!signed_nonzeros.contains(signed_two));

  std2::vector<std2::optional<signed char>> optional_signed_nonzeros =
      repeat(std2::optional<signed char>(.some(minus_one)), 64);
  mut optional_signed_nonzeros[31] = .none;
  std2::optional<signed char> some_minus_one = .some(minus_one);
  std2::optional<signed char> some_signed_one = .some(signed_one);
  std2::optional<signed char> signed_none = .none;
  CHECK(optional_signed_nonzeros.contains(some_minus_one));
  CHECK(optional_signed_nonzeros.contains(signed_none));
  CHECK(!optional_signed_nonzeros.contains(some_signed_one));

  std2::vector<Ordering> orderings = repeat(Ordering::Less, 64);
  mut orderings[31] = Ordering::Greater;
  Ordering less = Ordering::Less;
  Ordering greater = Ordering::Greater;
  Ordering equal = Ordering::Equal;
  CHECK(orderings.contains(less));
  CHECK(orderings.contains(greater));
  CHECK(!orderings.contains(equal));

  char a = 'A';
  char q = 'Q';
  char z = 'Z';
  std2::vector<char> ascii = repeat(a, 64);
  mut ascii[31] = z;
  CHECK(ascii.contains(a));
  CHECK(ascii.contains(z));
  CHECK(!ascii.contains(q));
}

long position(const std2::vector<int>^ b, int value) safe {
  return match(std2::find(b.slice(), value)) -> long { .some(i) => (long)i; .none => -1; };
}

void test_position() safe {
  std2::vector<int> b { 1, 2, 3, 5, 5 };
  CHECK_EQ(position(b, 9), -1);
  CHECK_EQ(position(b, 5), 3);
  CHECK_EQ(position(b, 3), 2);
  CHECK_EQ(position(b, 0), -1);
}

// Ok(i): found, at i.  Err(i): not found; it would go at i.
bool ok(const std2::vector<int>^ b, int value, std::size_t i) safe {
  return std2::binary_search(b.slice(), value) && std2::lower_bound(b.slice(), value) == i;
}

bool err(const std2::vector<int>^ b, int value, std::size_t i) safe {
  return !std2::binary_search(b.slice(), value) && std2::lower_bound(b.slice(), value) == i;
}

void test_binary_search() safe {
  std2::vector<int> b { };
  CHECK(err(b, 5, 0));

  b = std2::vector<int> { 4 };
  CHECK(err(b, 3, 0));
  CHECK(ok(b, 4, 0));
  CHECK(err(b, 5, 1));

  b = std2::vector<int> { 1, 2, 4, 6, 8, 9 };
  CHECK(err(b, 5, 3));
  CHECK(ok(b, 6, 3));
  CHECK(err(b, 7, 4));
  CHECK(ok(b, 8, 4));

  b = std2::vector<int> { 1, 2, 4, 5, 6, 8 };
  CHECK(err(b, 9, 6));

  b = std2::vector<int> { 1, 2, 4, 6, 7, 8, 9 };
  CHECK(ok(b, 6, 3));
  CHECK(err(b, 5, 3));
  CHECK(ok(b, 8, 5));

  b = std2::vector<int> { 1, 2, 4, 5, 6, 8, 9 };
  CHECK(err(b, 7, 5));
  CHECK(err(b, 0, 0));

  b = std2::vector<int> { 1, 3, 3, 3, 7 };
  CHECK(err(b, 0, 0));
  CHECK(ok(b, 1, 0));
  CHECK(err(b, 2, 1));
  // Ok(1..=3): found, somewhere in the run of 3s.
  int three = 3;
  CHECK(std2::binary_search(b.slice(), three));
  CHECK(std2::lower_bound(b.slice(), three) >= 1u && std2::lower_bound(b.slice(), three) <= 3u);
  CHECK(std2::upper_bound(b.slice(), three) - 1 >= 1u && std2::upper_bound(b.slice(), three) - 1 <= 3u);
  CHECK(err(b, 4, 4));
  CHECK(err(b, 5, 4));
  CHECK(err(b, 6, 4));
  CHECK(ok(b, 7, 4));
  CHECK(err(b, 8, 5));
}

void test_rotate_left() safe {
  const std::size_t N = 600;
  std2::vector<std::size_t> a { };
  for (std::size_t i = 0; i < N; ++i) mut a.push_back(i);

  std2::rotate(mut a.slice(), 42);
  std::size_t k = N - 42;

  for (std::size_t i = 0; i < N; ++i) CHECK_EQ(a[(i + k) % N], i);
}

void test_rotate_right() safe {
  const std::size_t N = 600;
  std2::vector<std::size_t> a { };
  for (std::size_t i = 0; i < N; ++i) mut a.push_back(i);

  std2::rotate(mut a.slice(), N - 42);

  for (std::size_t i = 0; i < N; ++i) CHECK_EQ(a[(i + 42) % N], i);
}

void brute_force_rotate_test_0() safe {
  // In case of edge cases involving multiple algorithms
  std::size_t n = 300;
  for (std::size_t len = 0; len < n; ++len) {
    for (std::size_t s = 0; s < len; ++s) {
      auto v = std2::vector<std::size_t>::with_capacity(len);
      for (std::size_t i = 0; i < len; ++i) mut v.push_back(i);
      std2::rotate(mut v.slice(), len - s);
      for (std::size_t i = 0; i < v.size(); ++i)
        CHECK_EQ(v[i], (v.size() + (i - s)) % v.size());
    }
  }
}

struct four {
  std::size_t first;
  std::size_t rest[3];
};

void brute_force_rotate_test_1() safe {
  // A wider element than the test above.
  std::size_t n = 30;
  for (std::size_t len = 0; len < n; ++len) {
    for (std::size_t s = 0; s < len; ++s) {
      auto v = std2::vector<four>::with_capacity(len);
      for (std::size_t i = 0; i < len; ++i) mut v.push_back(four{i, {0, 0, 0}});
      std2::rotate(mut v.slice(), len - s);
      for (std::size_t i = 0; i < v.size(); ++i)
        CHECK_EQ(v[i].first, (v.size() + (i - s)) % v.size());
    }
  }
}

struct Foo/(a) {
  const std2::cell<long>^/a x;
  explicit Foo(const std2::cell<long>^/a c) safe : x(c) { }
  ~Foo() safe { x.set(x.get() + 1); }
};

void test_slice_run_destructors() safe {
  // Make sure that destructors get run on the elements of a slice.
  std2::cell<long> counter(0);
  const std2::cell<long>^ x = ^const counter;
  {
    std2::vector<Foo> l { };
    mut l.push_back(Foo(x));
    CHECK_EQ(l[0].x.get(), 0);
  }
  CHECK_EQ(x.get(), 1);
}

int main() safe {
  test_contains_bytewise_types();
  test_position();
  test_binary_search();
  test_rotate_left();
  test_rotate_right();
  brute_force_rotate_test_0();
  brute_force_rotate_test_1();
  test_slice_run_destructors();
  return 0;
}
