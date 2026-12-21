// Translated from rust-lang/rust library/alloctests/tests/sort/tests.rs and
// patterns.rs at commit 7814736. The originals are licensed under MIT or
// Apache-2.0; this translation is under the same terms.
//
// tests.rs holds generic test functions and instantiates each one twice,
// for sort_unstable and for sort; here each runs for std2::sort and for
// std2::stable_sort. Of its 218 functions per sort, 97 are translated:
// basic, int_edge, sort_vs_sort_by, box_value, stability_legacy, 15 of the
// 19 correct_i32 patterns, and 7 of the 8 patterns of each of correct_u64,
// correct_string, stability_i32, stability_string, observable_is_less,
// deterministic_i32, deterministic_string, self_cmp_i32, self_cmp_string,
// violate_ord_retain_orig_set_i32 and violate_ord_retain_orig_set_string.
// Not translated:
//   - the random_z1, random_z1_03 and random_z2 patterns (14 functions),
//     which draw from a Zipf distribution implemented in zipf.rs, and the
//     saw_mixed_range pattern (1).
//   - tests of unwinding out of the comparison (32): panic_retain_orig_set
//     and panic_observable_is_less. std2 panics abort.
//   - element types std2 has no ordered counterpart of (72): u128, f128,
//     the 1 KiB FFI struct, Rc<dyn Trait>, and Cell<i32>, which is ordered
//     in Rust and not in std2.
//   - fixed_seed and fixed_seed_rand_vec_prefix (2): they test the Rust
//     file's random source, which is replaced here.
//   - the lines of basic that sort slices of the unit type: std2 has no
//     type of size zero.
//   - partial.rs (2 tests): partial_sort, which std2 doesn't have.
// violate_ord_retain_orig_set is translated without its catch_unwind: a
// std2 sort given a comparison that is not an ordering returns normally, so
// there is nothing to catch.
// Rust's comparison gives an Ordering; std2's says whether the first
// argument orders before the second, so `cmp(a, b)` is passed as
// `cmp(a, b) == Less`. Box<i32> elements are a counted element type. The
// patterns come from a fixed-seed generator in this file in place of the
// rand crate; no test depends on the values it produces. The lengths stop
// at 100,000 for the integer tests (1,100,000 in Rust) and at 10,000 for
// the others, as in Rust.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"
#include <cstdint>

#feature on safety

enum class Ordering { Less, Equal, Greater };

template<class T>
Ordering cmp(const T^ a, const T^ b) safe {
  if (*a < *b) return Ordering::Less;
  if (*b < *a) return Ordering::Greater;
  return Ordering::Equal;
}

// ---------------------------------------------------------------------------
// patterns.rs

struct rng {
  std::uint64_t state;

  std::uint64_t next(self^) safe {
    std::uint64_t x = self->state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    self->state = x;
    return x;
  }
};

rng seeded() safe { return rng { 0x9e3779b97f4a7c15ull }; }

std2::vector<int> random(std::size_t len) safe {
  rng r = seeded();
  std2::vector<int> v { };
  for (std::size_t i = 0; i < len; ++i) mut v.push_back((int)(std::uint32_t)(mut r.next() >> 32));
  return rel v;
}

// Values in [lo, hi).
std2::vector<int> random_uniform(std::size_t len, int lo, int hi) safe {
  rng r = seeded();
  std2::vector<int> v { };
  std::uint64_t width = (std::uint64_t)(hi - lo);
  for (std::size_t i = 0; i < len; ++i) mut v.push_back(lo + (int)((mut r.next() >> 11) % width));
  return rel v;
}

std2::vector<int> random_sorted(std::size_t len, std::size_t sorted_percent) safe {
  std2::vector<int> v = random(len);
  std::size_t sorted_len = (len * sorted_percent + 50) / 100;
  std2::sort(std2::subslice(mut v.slice(), 0, sorted_len));
  return rel v;
}

std2::vector<int> all_equal(std::size_t len) safe {
  std2::vector<int> v { };
  mut v.resize(len, 66);
  return rel v;
}

std2::vector<int> ascending(std::size_t len) safe {
  std2::vector<int> v { };
  for (std::size_t i = 0; i < len; ++i) mut v.push_back((int)i);
  return rel v;
}

std2::vector<int> descending(std::size_t len) safe {
  std2::vector<int> v { };
  for (std::size_t i = len; i > 0; --i) mut v.push_back((int)(i - 1));
  return rel v;
}

bool int_after(const int^ a, const int^ b) safe { return *b < *a; }

// round(log2(len))
std::size_t log2_rounded(std::size_t len) safe {
  std::size_t k = 0;
  while ((std::size_t(1) << (k + 1)) <= len) ++k;
  // len is in [2^k, 2^(k+1)); it rounds up when len >= 2^(k + 1/2), which is
  // len * len >= 2^(2k + 1).
  if (len * len >= (std::size_t(1) << (2 * k + 1))) ++k;
  return k;
}

std2::vector<int> saw_mixed(std::size_t len, std::size_t saw_count) safe {
  if (len == 0) return std2::vector<int> { };
  std2::vector<int> vals = random(len);
  std::size_t chunk_size = len / (saw_count == 0 ? 1 : saw_count);
  if (chunk_size == 0) chunk_size = 1;
  std2::vector<int> directions = random_uniform(len / chunk_size + 1, 0, 2);
  std::size_t i = 0;
  for (std::size_t lo = 0; lo < len; lo += chunk_size) {
    std::size_t hi = lo + chunk_size < len ? lo + chunk_size : len;
    if (directions[i] == 0) std2::sort(std2::subslice(mut vals.slice(), lo, hi));
    else std2::sort(std2::subslice(mut vals.slice(), lo, hi), int_after);
    ++i;
  }
  return rel vals;
}

std2::vector<int> pipe_organ(std::size_t len) safe {
  std2::vector<int> vals = random(len);
  std2::sort(std2::subslice(mut vals.slice(), 0, len / 2));
  std2::sort(std2::subslice(mut vals.slice(), len / 2, len), int_after);
  return rel vals;
}

enum class pattern {
  random, random_d2, random_d20, random_s95, ascending, descending, saw_mixed,
  // The patterns only correct_i32 adds.
  random_d4, random_d8, random_d311, random_d1024, random_s50, narrow,
  all_equal, pipe_organ,
};

const std::size_t default_patterns = 7;
const std::size_t all_patterns = 15;

std2::vector<int> make(pattern p, std::size_t len) safe {
  switch (p) {
  case pattern::random: return random(len);
  case pattern::random_d2: return random_uniform(len, 0, 2);
  case pattern::random_d20: return random_uniform(len, 0, 16);
  case pattern::random_s95: return random_sorted(len, 95);
  case pattern::ascending: return ascending(len);
  case pattern::descending: return descending(len);
  case pattern::saw_mixed: return saw_mixed(len, log2_rounded(len));
  case pattern::random_d4: return random_uniform(len, 0, 4);
  case pattern::random_d8: return random_uniform(len, 0, 8);
  case pattern::random_d311: return random_uniform(len, 0, 311);
  case pattern::random_d1024: return random_uniform(len, 0, 1024);
  case pattern::random_s50: return random_sorted(len, 50);
  case pattern::narrow: return random_uniform(len, 0, (int)log2_rounded(len) * 100 + 1);
  case pattern::all_equal: return all_equal(len);
  case pattern::pipe_organ: return pipe_organ(len);
  }
  return std2::vector<int> { };
}

// ---------------------------------------------------------------------------
// tests.rs

const std::size_t TEST_LENGTHS[] = {
  2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 16, 17, 20, 24, 30, 32, 33, 35, 50, 100, 200,
  500, 1000, 2048, 5000, 10000, 100000,
};
const std::size_t all_lengths = 27;
const std::size_t short_lengths = 26;

template<class T>
void sort_impl([T; dyn]^ v, bool stable) safe {
  if (stable) std2::stable_sort(v);
  else std2::sort(v);
}

template<class T, class F>
void sort_by_impl([T; dyn]^ v, F less, bool stable) safe {
  if (stable) std2::stable_sort(v, rel less);
  else std2::sort(v, rel less);
}

template<class T>
void check_is_sorted(std2::vector<T> v, bool stable) safe {
  std::size_t len = v.size();
  sort_impl(mut v.slice(), stable);
  CHECK_EQ(v.size(), len);
  for (std::size_t i = 1; i < len; ++i) CHECK(!(v[i] < v[i - 1]));
}

std::uint32_t shift_i32_to_u32(int val) safe {
  return (std::uint32_t)((std::int64_t)val + 2147483648ll);
}

int reverse_shift_i32_to_u32(std::uint32_t val) safe {
  return (int)((std::int64_t)val - 2147483648ll);
}

int i32_from_i32(int val) safe { return val; }
int i32_from_i32_ref(const int^ val) safe { return *val; }

// Extends the value into the 64 bit range, while preserving input order.
std::uint64_t extend_i32_to_u64(int val) safe {
  return (std::uint64_t)shift_i32_to_u32(val) * 2147483647ull;
}

// format!("{:010}", shift_i32_to_u32(val))
std2::string string_from_i32(int val) safe {
  std2::string digits = std2::to_string(shift_i32_to_u32(val));
  std2::string s { };
  for (std::size_t n = digits.size(); n < 10; ++n) mut s += "0";
  mut s += digits.str();
  return rel s;
}

int i32_from_string(const std2::string^ val) safe {
  return reverse_shift_i32_to_u32(std2::parse<std::uint32_t>(val.str()).or_panic());
}

unit::counted box_from_i32(int val) safe { return unit::counted(val); }

template<class T, class Into>
void test_is_sorted(std::size_t len, Into into, pattern p, bool stable) safe {
  std2::vector<int> data = make(p, len);
  std2::vector<T> test_data { };
  for (const int^ x : data) mut test_data.push_back(into(*x));
  check_is_sorted<T>(rel test_data, stable);
}

void basic(bool stable) safe {
  check_is_sorted(std2::vector<int> { }, stable);
  check_is_sorted(std2::vector<int> { 77 }, stable);
  check_is_sorted(std2::vector<int> { 2, 3 }, stable);
  check_is_sorted(std2::vector<int> { 2, 3, 6 }, stable);
  check_is_sorted(std2::vector<int> { 2, 3, 99, 6 }, stable);
  check_is_sorted(std2::vector<int> { 2, 7709, 400, 90932 }, stable);
  check_is_sorted(std2::vector<int> { 15, -1, 3, -1, -3, -1, 7 }, stable);
}

// Ensure that the sort can handle integer edge cases.
void int_edge(bool stable) safe {
  const int MIN = -2147483647 - 1;
  const int MAX = 2147483647;
  check_is_sorted(std2::vector<int> { MIN, MAX }, stable);
  check_is_sorted(std2::vector<int> { MAX, MIN }, stable);
  check_is_sorted(std2::vector<int> { MIN, 3 }, stable);
  check_is_sorted(std2::vector<int> { MIN, -3 }, stable);
  check_is_sorted(std2::vector<int> { MIN, -3, MAX }, stable);
  check_is_sorted(std2::vector<int> { MIN, -3, MAX, MIN, 5 }, stable);
  check_is_sorted(std2::vector<int> { MAX, 3, MIN, 5, MIN, -3, 60, 200, 50, 7, 10 }, stable);

  const std::uint64_t UMIN = 0;
  const std::uint64_t UMAX = ~std::uint64_t(0);
  check_is_sorted(std2::vector<std::uint64_t> { UMIN, UMAX }, stable);
  check_is_sorted(std2::vector<std::uint64_t> { UMAX, UMIN }, stable);
  check_is_sorted(std2::vector<std::uint64_t> { UMIN, 3 }, stable);
  check_is_sorted(std2::vector<std::uint64_t> { UMIN, UMAX - 3 }, stable);
  check_is_sorted(std2::vector<std::uint64_t> { UMIN, UMAX - 3, UMAX }, stable);
  check_is_sorted(std2::vector<std::uint64_t> { UMIN, UMAX - 3, UMAX, UMIN, 5 }, stable);
  check_is_sorted(std2::vector<std::uint64_t> {
    UMAX, 3, UMIN, 5, UMIN, UMAX - 3, 60, 200, 50, 7, 10 }, stable);

  std2::vector<int> large = random(TEST_LENGTHS[all_lengths - 2]);
  mut large.push_back(MAX);
  mut large.push_back(MIN);
  mut large.push_back(MAX);
  check_is_sorted(rel large, stable);
}

// Ensure that sort and sort_by produce the same result.
void sort_vs_sort_by(bool stable) safe {
  std2::vector<int> input_normal { 800, 3, -801, 5, -801, -3, 60, 200, 50, 7, 10 };
  std2::vector<int> expected { -801, -801, -3, 3, 5, 7, 10, 50, 60, 200, 800 };

  std2::vector<int> input_sort_by = cpy input_normal;

  sort_impl(mut input_normal.slice(), stable);
  sort_by_impl(mut input_sort_by.slice(), [](const int^ a, const int^ b) safe {
    return cmp(a, b) == Ordering::Less;
  }, stable);

  CHECK(input_normal == expected);
  CHECK(input_sort_by == expected);
}

void box_value(bool stable) safe {
  const std::size_t lens[] = { 3, 9, 35, 56, 132 };
  for (std::size_t i = 0; i < 5; ++i) {
    test_is_sorted<unit::counted>(lens[i], box_from_i32, pattern::random, stable);
    {
      std2::vector<int> data = random_sorted(lens[i], 80);
      std2::vector<unit::counted> boxes { };
      for (const int^ x : data) mut boxes.push_back(unit::counted(*x));
      check_is_sorted(rel boxes, stable);
    }
    CHECK_EQ(unit::live(), 0);
  }
}

void correct_i32(bool stable) safe {
  for (std::size_t p = 0; p < all_patterns; ++p)
    for (std::size_t i = 0; i < all_lengths; ++i)
      test_is_sorted<int>(TEST_LENGTHS[i], i32_from_i32, (pattern)p, stable);
}

void correct_u64(bool stable) safe {
  for (std::size_t p = 0; p < default_patterns; ++p)
    for (std::size_t i = 0; i < all_lengths; ++i)
      test_is_sorted<std::uint64_t>(TEST_LENGTHS[i], extend_i32_to_u64, (pattern)p, stable);
}

void correct_string(bool stable) safe {
  for (std::size_t p = 0; p < default_patterns; ++p)
    for (std::size_t i = 0; i < short_lengths; ++i)
      test_is_sorted<std2::string>(TEST_LENGTHS[i], string_from_i32, (pattern)p, stable);
}

// (n, count) packed as the low and the high half of a u64.
std::uint64_t i32_tup_as_u64(int n, int count) safe {
  return (std::uint64_t)(std::uint32_t)n | ((std::uint64_t)(std::uint32_t)count << 32);
}

int tup_first(std::uint64_t val) safe { return (int)(std::uint32_t)val; }
int tup_second(std::uint64_t val) safe { return (int)(std::uint32_t)(val >> 32); }

// The elements are tagged with their order of appearance among those with
// the same key, and sorted by key alone: a stable sort leaves each key's
// tags ascending.
void stability_legacy(bool stable) safe {
  if (!stable) return;

  const std::size_t rounds = 10;
  std2::vector<int> rand_vals = random_uniform(5000, 0, 10);
  std::size_t rand_idx = 0;

  for (std::size_t len = 2; len < 3010; ++len) {
    if (len == 55) len = 3000;
    for (std::size_t round = 0; round < rounds; ++round) {
      int counts[10] = { };
      std2::vector<std::uint64_t> v { };
      for (std::size_t i = 0; i < len; ++i) {
        int n = rand_vals[rand_idx];
        ++rand_idx;
        if (rand_idx >= rand_vals.size()) rand_idx = 0;
        counts[n] += 1;
        mut v.push_back(i32_tup_as_u64(n, counts[n]));
      }

      sort_by_impl(mut v.slice(), [](const std::uint64_t^ a, const std::uint64_t^ b) safe {
        return tup_first(*a) < tup_first(*b);
      }, stable);

      for (std::size_t i = 1; i < len; ++i) {
        int a0 = tup_first(v[i - 1]);
        int a1 = tup_second(v[i - 1]);
        int b0 = tup_first(v[i]);
        int b1 = tup_second(v[i]);
        CHECK(a0 < b0 || (a0 == b0 && a1 <= b1));
      }
    }
  }
}

template<class T, class Into>
void stability_with_patterns(std::size_t len, Into into, pattern p, bool stable) safe {
  if (!stable) return;

  std2::vector<int> pat = make(p, len);
  int counts[128] = { };
  std2::vector<std2::pair<T, int>> v { };
  for (const int^ val : pat) {
    // saturating_abs() % 128
    int magnitude = *val == -2147483647 - 1 ? 2147483647 : (*val < 0 ? -*val : *val);
    int n = magnitude % 128;
    counts[n] += 1;
    mut v.push_back(std2::make_pair(into(n), counts[n]));
  }

  sort_impl(mut v.slice(), stable);

  for (std::size_t i = 1; i < v.size(); ++i) CHECK(!(v[i] < v[i - 1]));
}

void stability(bool stable) safe {
  for (std::size_t p = 0; p < default_patterns; ++p) {
    for (std::size_t i = 0; i < short_lengths; ++i) {
      stability_with_patterns<int>(TEST_LENGTHS[i], i32_from_i32, (pattern)p, stable);
      stability_with_patterns<std2::string>(TEST_LENGTHS[i], string_from_i32, (pattern)p, stable);
    }
  }
}

struct CompCount {
  int val;
  std2::cell<unsigned> comp_count;
};

// Check that each is_less call the sort makes is one the elements see: a
// sort must not compare copies it made of interior-mutable elements.
void observable_is_less(std::size_t len, pattern p, bool stable) safe {
  std2::vector<int> pat = make(p, len);
  std2::vector<CompCount> test_input { };
  for (const int^ val : pat) mut test_input.push_back(CompCount { *val, std2::cell<unsigned>(0) });

  std2::cell<std::uint64_t> comp_count_global(0);
  const std2::cell<std::uint64_t>^ global = ^const comp_count_global;

  sort_by_impl(mut test_input.slice(), [global](const CompCount^ a, const CompCount^ b) safe {
    a->comp_count.set(a->comp_count.get() + 1);
    b->comp_count.set(b->comp_count.get() + 1);
    global->set(global->get() + 1);
    return a->val < b->val;
  }, stable);

  std::uint64_t total_inner = 0;
  for (std::size_t i = 0; i < test_input.size(); ++i) total_inner += test_input[i].comp_count.get();

  CHECK_EQ(total_inner, comp_count_global.get() * 2);
}

void observable_is_less_all(bool stable) safe {
  for (std::size_t p = 0; p < default_patterns; ++p)
    for (std::size_t i = 0; i < short_lengths; ++i)
      observable_is_less(TEST_LENGTHS[i], (pattern)p, stable);
}

// A property the sorts are meant to have: the same input and comparison
// give the same output.
template<class T, class Into, class From>
void deterministic(std::size_t len, Into into, From from, pattern p, bool stable) safe {
  std2::vector<int> pat = make(p, len);
  std2::vector<T> test_input { };
  for (const int^ val : pat) mut test_input.push_back(into(*val));
  std2::vector<T> test_input_clone = cpy test_input;

  auto comparison_fn = [from](const T^ a, const T^ b) safe {
    return from(a) % 10000 < from(b) % 10000;
  };

  sort_by_impl(mut test_input.slice(), cpy comparison_fn, stable);
  sort_by_impl(mut test_input_clone.slice(), cpy comparison_fn, stable);

  CHECK(test_input == test_input_clone);
}

// A sort never compares an element with itself.
template<class T, class Into>
void self_cmp(std::size_t len, Into into, pattern p, bool stable) safe {
  std2::vector<int> pat = make(p, len);
  std2::vector<T> test_input { };
  for (const int^ val : pat) mut test_input.push_back(into(*val));

  sort_by_impl(mut test_input.slice(), [](const T^ a, const T^ b) safe {
    unsafe { CHECK(addr *a != addr *b); }
    return *a < *b;
  }, stable);

  for (std::size_t i = 1; i < test_input.size(); ++i) CHECK(!(test_input[i] < test_input[i - 1]));
}

void deterministic_and_self_cmp(bool stable) safe {
  for (std::size_t p = 0; p < default_patterns; ++p) {
    for (std::size_t i = 0; i < short_lengths; ++i) {
      std::size_t len = TEST_LENGTHS[i];
      deterministic<int>(len, i32_from_i32, i32_from_i32_ref, (pattern)p, stable);
      deterministic<std2::string>(len, string_from_i32, i32_from_string, (pattern)p, stable);
      self_cmp<int>(len, i32_from_i32, (pattern)p, stable);
      self_cmp<std2::string>(len, string_from_i32, (pattern)p, stable);
    }
  }
}

template<class T, class From>
std::int64_t sum_of(const std2::vector<T>^ v, From from) safe {
  std::int64_t sum = 0;
  for (std::size_t i = 0; i < v.size(); ++i) sum += from(v[i]);
  return sum;
}

template<class T, class Into, class From, class F>
void violate_with(std::size_t len, Into into, From from, pattern p, F less, bool stable) safe {
  std2::vector<int> pat = make(p, len);
  std2::vector<T> test_data { };
  for (const int^ val : pat) mut test_data.push_back(into(*val));
  std::int64_t sum_before = sum_of(test_data, from);

  sort_by_impl(mut test_data.slice(), rel less, stable);

  // If the sum before and after don't match, it means the set of elements
  // hasn't remained the same.
  CHECK_EQ(test_data.size(), len);
  CHECK_EQ(sum_before, sum_of(test_data, from));
}

// A user may give a comparison that is not an ordering. The sort then
// leaves the elements in some order, and must still leave every one of
// them in the slice exactly once and touch nothing outside it.
template<class T, class Into, class From>
void violate_ord_retain_orig_set(std::size_t len, Into into, From from, pattern p, bool stable) safe {
  std2::vector<int> random_orderings = random_uniform(10000, 0, 2);
  const std2::vector<int>^ orderings = ^const random_orderings;

  std2::cell<std::size_t> random_idx_a(0);
  std2::cell<std::size_t> random_idx_b(0);
  std2::cell<std::size_t> random_idx_c(0);
  std2::cell<int> last_element_a(-1);
  std2::cell<int> last_element_b(-1);
  std2::cell<std::size_t> rand_counter_b(0);
  std2::cell<std::size_t> rand_counter_c(0);
  std2::cell<std::size_t> streak_counter_a(0);
  std2::cell<std::size_t> streak_counter_b(0);

  const std2::cell<std::size_t>^ idx_a = ^const random_idx_a;
  const std2::cell<std::size_t>^ idx_b = ^const random_idx_b;
  const std2::cell<std::size_t>^ idx_c = ^const random_idx_c;
  const std2::cell<int>^ last_a = ^const last_element_a;
  const std2::cell<int>^ last_b = ^const last_element_b;
  const std2::cell<std::size_t>^ counter_b = ^const rand_counter_b;
  const std2::cell<std::size_t>^ counter_c = ^const rand_counter_c;
  const std2::cell<std::size_t>^ streak_a = ^const streak_counter_a;
  const std2::cell<std::size_t>^ streak_b = ^const streak_counter_b;

  // A value from the random orderings, going round them.
  auto next_random = [orderings](const std2::cell<std::size_t>^ idx) safe -> std::size_t {
    std::size_t ridx = idx->get();
    idx->set(ridx + 1 == orderings->size() ? 0 : ridx + 1);
    return (std::size_t)(*orderings)[ridx];
  };

  // A random result.
  violate_with<T>(len, into, from, p, [next_random, idx_a](const T^ a, const T^ b) safe {
    return next_random(idx_a) == 0;
  }, stable);

  // Everything is less than everything.
  violate_with<T>(len, into, from, p, [](const T^ a, const T^ b) safe { return true; }, stable);

  // Everything is equal to, or greater than, everything.
  violate_with<T>(len, into, from, p, [](const T^ a, const T^ b) safe { return false; }, stable);

  // Equal means less, else greater.
  violate_with<T>(len, into, from, p, [](const T^ a, const T^ b) safe {
    return !(*a < *b) && !(*b < *a);
  }, stable);

  // Transitive breaker: the answer is turned round when the first argument
  // is the one last seen there and the second is not.
  violate_with<T>(len, into, from, p, [from, last_a, last_b](const T^ a, const T^ b) safe {
    int lea = last_a->get();
    int leb = last_b->get();
    int a_as_i32 = from(a);
    int b_as_i32 = from(b);
    last_a->set(a_as_i32);
    last_b->set(b_as_i32);
    if (a_as_i32 == lea && b_as_i32 != leb) return *b < *a;
    return *a < *b;
  }, stable);

  // Sampled random 1% of comparisons are reversed.
  violate_with<T>(len, into, from, p, [next_random, idx_b, counter_b](const T^ a, const T^ b) safe {
    counter_b->set(counter_b->get() + next_random(idx_b));
    if (counter_b->get() >= 100) {
      counter_b->set(0);
      return *b < *a;
    }
    return *a < *b;
  }, stable);

  // Sampled random 33% of comparisons are reversed.
  violate_with<T>(len, into, from, p, [next_random, idx_c, counter_c](const T^ a, const T^ b) safe {
    counter_c->set(counter_c->get() + next_random(idx_c));
    if (counter_c->get() >= 3) {
      counter_c->set(0);
      return *b < *a;
    }
    return *a < *b;
  }, stable);

  // STREAK_LEN comparisons yield a.cmp(b), then STREAK_LEN comparisons
  // less. This can discover bugs that neither, random Ord, or just Less or
  // Greater can find, because it can push a pointer further than expected.
  violate_with<T>(len, into, from, p, [streak_a](const T^ a, const T^ b) safe {
    const std::size_t STREAK_LEN = 50;
    streak_a->set(streak_a->get() + 1);
    if (streak_a->get() <= STREAK_LEN) return *a < *b;
    if (streak_a->get() == STREAK_LEN * 2) streak_a->set(0);
    return true;
  }, stable);

  // See above.
  violate_with<T>(len, into, from, p, [streak_b](const T^ a, const T^ b) safe {
    const std::size_t STREAK_LEN = 50;
    streak_b->set(streak_b->get() + 1);
    if (streak_b->get() <= STREAK_LEN) return *a < *b;
    if (streak_b->get() == STREAK_LEN * 2) streak_b->set(0);
    return false;
  }, stable);
}

void violate_ord(bool stable) safe {
  for (std::size_t p = 0; p < default_patterns; ++p) {
    for (std::size_t i = 0; i < short_lengths; ++i) {
      std::size_t len = TEST_LENGTHS[i];
      violate_ord_retain_orig_set<int>(len, i32_from_i32, i32_from_i32_ref, (pattern)p, stable);
      violate_ord_retain_orig_set<std2::string>(len, string_from_i32, i32_from_string, (pattern)p, stable);
    }
  }
}

void all(bool stable) safe {
  basic(stable);
  int_edge(stable);
  sort_vs_sort_by(stable);
  box_value(stable);
  correct_i32(stable);
  correct_u64(stable);
  correct_string(stable);
  stability_legacy(stable);
  stability(stable);
  observable_is_less_all(stable);
  deterministic_and_self_cmp(stable);
  violate_ord(stable);
}

int main() safe {
  all(false);
  all(true);
  CHECK_EQ(unit::live(), 0);
  return 0;
}
