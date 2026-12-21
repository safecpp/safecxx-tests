// Translated from rust-lang/rust
// library/alloc/src/collections/btree/map/tests.rs at commit 7814736. The
// original is licensed under MIT or Apache-2.0; this translation is under
// the same terms.
//
// 16 of the file's 121 tests are translated, some of them in part as their
// comments say: std2::map keeps its entries in one sorted vector, so the
// assertions about tree height and the invariant checks (map.check()) have
// nothing to apply to and are left out. The seven range tests read a range
// as the entries between lower_bound / upper_bound positions. Not
// translated:
//   - the structure of the tree's nodes: test_levels,
//     test_insert_into_full_height_0, test_insert_into_full_height_1, and
//     the tests driven by the test-only Governor / CrashTestDummy types
//     (test_check_ord_chaos, test_check_invariants_ord_chaos,
//     test_range_finding_ill_order_in_map,
//     test_range_finding_ill_order_in_range_ord, test_append_ord_chaos,
//     test_merge_ord_chaos, test_insert_remove_intertwined_ord_chaos)
//   - a range whose bounds are out of order panics in the original; the
//     positions std2::map returns do not: test_range_equal_excluded, the
//     four test_range_backwards_* tests, the three test_range_panic_* tests
//   - a mutable range, a range looked up by a borrowed form of the key,
//     cursors and the entry API: test_range_mut, test_range_borrowed_key,
//     test_entry, test_occupied_entry_key, test_vacant_entry_key,
//     test_vacant_entry_no_insert, test_first_last_entry, test_try_insert,
//     the test_cursor* tests, cursor_peek_prev_agrees_with_cursor_mut
//   - std2::map has no such function (==, keys / values, get_key_value,
//     pop_first / pop_last, append, merge, split_off, extend, clone_from,
//     from an array, id-based insertion): test_values_mut, test_borrow,
//     test_extend_ref, test_clone_from, test_ord_absence, test_pop_first_last,
//     test_get_key_value, the two macro-generated append / merge test
//     families, the seven test_split_off* tests, test_into_keys,
//     test_into_values, from_array, test_id_based_insert,
//     test_id_based_append, test_id_based_merge
//   - reverse, mutable and double-ended iteration, iterator adaptors,
//     retain, extract_if: test_iter_rev, test_iter_mut_mutation,
//     test_iter_entering_root_twice,
//     test_iter_descending_to_same_node_twice, test_iter_mixed, test_retain,
//     and the twenty-one extract_if tests (empty ... height_2_removing_all)
//   - unwinding: drop_panic_leak, pred_panic_leak, pred_panic_reuse,
//     test_clear_drop_panic_leak, test_clone_panic_leak_height_0,
//     test_clone_panic_leak_height_1, test_append_drop_leak,
//     test_merge_drop_leak, test_merge_conflict_drop_leak, the four
//     test_into_iter_drop_leak* tests, test_drop_map_elements_multi_level_panic
//   - allocator APIs: test_drop_map_elements_multi_level,
//     test_drop_empty_map_allocator
//   - a key with an ordering that is deliberately wrong: test_bad_zst
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using entry = std2::map_entry<std::size_t, std::size_t>;

std2::optional<std::size_t> some(std::size_t v) safe { return .some(v); }
std2::optional<std::size_t> none() safe { return .none; }

// The original's node::CAPACITY, MIN_INSERTS_HEIGHT_1 and
// MIN_INSERTS_HEIGHT_2, kept as the sizes the tests run with.
const std::size_t CAPACITY = 11;
const std::size_t MIN_INSERTS_HEIGHT_1 = CAPACITY + 1;
const std::size_t MIN_INSERTS_HEIGHT_2 = 89;

void test_basic_large() safe {
  std2::map<std::size_t, std::size_t> map{};
  std::size_t size = 10000;
  size = size + (size % 2); // round up to even number
  CHECK_EQ(map.size(), 0u);

  for (std::size_t i = 0; i < size; ++i) {
    CHECK(mut map.insert(i, 10 * i) == none());
    CHECK_EQ(map.size(), i + 1);
  }

  CHECK_EQ(map.first().or_panic()->key, 0u);
  CHECK_EQ(map.first().or_panic()->value, 0u);
  CHECK_EQ(map.last().or_panic()->key, size - 1);
  CHECK_EQ(map.last().or_panic()->value, 10 * (size - 1));
  CHECK_EQ(map.first().or_panic()->key, 0u);
  CHECK_EQ(map.last().or_panic()->key, size - 1);

  for (std::size_t i = 0; i < size; ++i) {
    CHECK_EQ(*map.get(i).or_panic(), i * 10);
  }

  for (std::size_t i = size; i < size * 2; ++i) {
    CHECK(map.get(i).is_none());
  }

  for (std::size_t i = 0; i < size; ++i) {
    CHECK(mut map.insert(i, 100 * i) == some(10 * i));
    CHECK_EQ(map.size(), size);
  }

  for (std::size_t i = 0; i < size; ++i) {
    CHECK_EQ(*map.get(i).or_panic(), i * 100);
  }

  for (std::size_t i = 0; i < size / 2; ++i) {
    std::size_t key = i * 2;
    CHECK(mut map.remove(key) == some(i * 200));
    CHECK_EQ(map.size(), size - i - 1);
  }

  for (std::size_t i = 0; i < size / 2; ++i) {
    std::size_t even = 2 * i;
    std::size_t odd = 2 * i + 1;
    CHECK(map.get(even).is_none());
    CHECK_EQ(*map.get(odd).or_panic(), i * 200 + 100);
  }

  for (std::size_t i = 0; i < size / 2; ++i) {
    std::size_t even = 2 * i;
    std::size_t odd = 2 * i + 1;
    CHECK(mut map.remove(even) == none());
    CHECK(mut map.remove(odd) == some(i * 200 + 100));
    CHECK_EQ(map.size(), size / 2 - i - 1);
  }
}

// The first and the last entry are (key, value), or the map is empty.
bool first_is(const std2::map<std::size_t, std::size_t>^ map, std::size_t k, std::size_t v) safe {
  const entry^ e = map.first().or_panic();
  return e->key == k && e->value == v;
}
bool last_is(const std2::map<std::size_t, std::size_t>^ map, std::size_t k, std::size_t v) safe {
  const entry^ e = map.last().or_panic();
  return e->key == k && e->value == v;
}

// In part: the original also asserts on keys(), values(), range(...) and
// height() at each step; std2::map has none of those.
void test_basic_small() safe {
  std2::map<std::size_t, std::size_t> map{};
  std::size_t one = 1;
  std::size_t two = 2;
  // Empty, root is absent (None):
  CHECK(mut map.remove(one) == none());
  CHECK_EQ(map.size(), 0u);
  CHECK(map.get(one).is_none());
  CHECK(mut map.get_mut(one).is_none());
  CHECK(map.first().is_none());
  CHECK(map.last().is_none());
  CHECK(mut map.insert(1, 1) == none());

  // 1 key-value pair:
  CHECK_EQ(map.size(), 1u);
  CHECK_EQ(*map.get(one).or_panic(), 1u);
  CHECK_EQ(*mut map.get_mut(one).or_panic(), 1u);
  CHECK(first_is(map, 1, 1));
  CHECK(last_is(map, 1, 1));
  CHECK(mut map.insert(1, 2) == some(1));
  CHECK_EQ(map.size(), 1u);
  CHECK_EQ(*map.get(one).or_panic(), 2u);
  CHECK_EQ(*mut map.get_mut(one).or_panic(), 2u);
  CHECK(first_is(map, 1, 2));
  CHECK(last_is(map, 1, 2));
  CHECK(mut map.insert(2, 4) == none());

  // 2 key-value pairs:
  CHECK_EQ(map.size(), 2u);
  CHECK_EQ(*map.get(two).or_panic(), 4u);
  CHECK_EQ(*mut map.get_mut(two).or_panic(), 4u);
  CHECK(first_is(map, 1, 2));
  CHECK(last_is(map, 2, 4));
  CHECK(mut map.remove(one) == some(2));

  // 1 key-value pair:
  CHECK_EQ(map.size(), 1u);
  CHECK(map.get(one).is_none());
  CHECK(mut map.get_mut(one).is_none());
  CHECK_EQ(*map.get(two).or_panic(), 4u);
  CHECK_EQ(*mut map.get_mut(two).or_panic(), 4u);
  CHECK(first_is(map, 2, 4));
  CHECK(last_is(map, 2, 4));
  CHECK(mut map.remove(two) == some(4));

  // Empty but root is owned (Some(...)):
  CHECK_EQ(map.size(), 0u);
  CHECK(map.get(one).is_none());
  CHECK(mut map.get_mut(one).is_none());
  CHECK(map.first().is_none());
  CHECK(map.last().is_none());
  CHECK(mut map.remove(one) == none());
}

// A value with no size, the original's `()`.
struct unit_value { };

// A key with no size; every key is equivalent to every other.
struct unit_key {
  bool operator<(self const^, unit_key const^ rhs) safe { return false; }
};

// In part: the original ends each round with `map.height() == None`.
void test_clear() safe {
  std2::map<std::size_t, unit_value> map{};
  std::size_t lens[4] { MIN_INSERTS_HEIGHT_1, MIN_INSERTS_HEIGHT_2, 0, CAPACITY };
  for (int n = 0; n < 4; ++n) {
    std::size_t len = lens[n];
    for (std::size_t i = 0; i < len; ++i) {
      mut map.insert(i, unit_value{});
    }
    CHECK_EQ(map.size(), len);
    mut map.clear();
    CHECK(map.empty());
  }
}

// In part: `m.iter().count()` is the number of entries, read here from
// entries().
void test_zst() safe {
  std2::map<unit_key, unit_value> m{};
  CHECK_EQ(m.size(), 0u);

  CHECK(mut m.insert(unit_key{}, unit_value{}).is_none());
  CHECK_EQ(m.size(), 1u);

  CHECK(mut m.insert(unit_key{}, unit_value{}).is_some());
  CHECK_EQ(m.size(), 1u);
  CHECK_EQ((*m.entries())~length, 1u);

  mut m.clear();
  CHECK_EQ(m.size(), 0u);

  for (int n = 0; n < 100; ++n) {
    mut m.insert(unit_key{}, unit_value{});
  }

  CHECK_EQ(m.size(), 1u);
  CHECK_EQ((*m.entries())~length, 1u);
}

// The original has no assertion but its closing invariant check; here the
// sanitizers the test is built with are what watch the run.
void test_insert_remove_intertwined() safe {
  const int loops = 1000000;
  std2::map<int, int> map{};
  int i = 1;
  const int offset = 165; // somewhat arbitrarily chosen to cover some code paths
  for (int n = 0; n < loops; ++n) {
    i = (i + offset) & 0xFF;
    mut map.insert(i, i);
    int other = 0xFF - i;
    mut map.remove(other);
  }
}

// In part: the original runs the same loop over iter(), iter_mut() and
// into_iter() and checks size_hint() at each step; std2::map has iter()
// only, and its iterator has no size_hint.
void test_iter() safe {
  const std::size_t size = 10000;
  std2::map<std::size_t, std::size_t> map{};
  for (std::size_t i = 0; i < size; ++i) {
    mut map.insert(i, i);
  }

  auto iter = map.iter();
  for (std::size_t i = 0; i < size; ++i) {
    const entry^ e = mut iter.next().or_panic();
    CHECK_EQ(e->key, i);
    CHECK_EQ(e->value, i);
  }
  CHECK(mut iter.next().is_none());
}

// The original mutates through values_mut() and reads through values();
// std2::map spells the first for_each and the second is read from
// entries().
void test_values_mut_mutation() safe {
  std2::map<int, std2::string> a{};
  mut a.insert(1, std2::string("hello"));
  mut a.insert(2, std2::string("goodbye"));

  mut a.for_each([](const int^ key, std2::string^ value) safe {
    mut value.append(std2::string_view("!"));
  });

  CHECK_EQ(a.size(), 2u);
  CHECK(a.entries()[0].value == std2::string("hello!"));
  CHECK(a.entries()[1].value == std2::string("goodbye!"));
}

// In part: the smallest and largest entry of iter() are first() and last();
// the original asks the same of iter_mut(), range(..), range_mut(..),
// keys(), values() and values_mut(), which std2::map does not have.
void test_iter_min_max() safe {
  std2::map<int, int> a{};
  CHECK(a.first().is_none());
  CHECK(a.last().is_none());
  mut a.insert(1, 42);
  mut a.insert(2, 24);
  CHECK_EQ(a.first().or_panic()->key, 1);
  CHECK_EQ(a.first().or_panic()->value, 42);
  CHECK_EQ(a.last().or_panic()->key, 2);
  CHECK_EQ(a.last().or_panic()->value, 24);
}

// std2::map has no ==, so two maps are compared entry by entry.
bool same_entries(const std2::map<std::size_t, std::size_t>^ a,
                  const std2::map<std::size_t, std::size_t>^ b) safe {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a.entries()[i].key != b.entries()[i].key) return false;
    if (a.entries()[i].value != b.entries()[i].value) return false;
  }
  return true;
}

void test_clone() safe {
  std2::map<std::size_t, std::size_t> map{};
  const std::size_t size = MIN_INSERTS_HEIGHT_1;
  CHECK_EQ(map.size(), 0u);

  for (std::size_t i = 0; i < size; ++i) {
    CHECK(mut map.insert(i, 10 * i) == none());
    CHECK_EQ(map.size(), i + 1);
    CHECK(same_entries(map, cpy map));
  }

  for (std::size_t i = 0; i < size; ++i) {
    CHECK(mut map.insert(i, 100 * i) == some(10 * i));
    CHECK_EQ(map.size(), size);
    CHECK(same_entries(map, cpy map));
  }

  for (std::size_t i = 0; i < size / 2; ++i) {
    std::size_t even = i * 2;
    CHECK(mut map.remove(even) == some(i * 200));
    CHECK_EQ(map.size(), size - i - 1);
    CHECK(same_entries(map, cpy map));
  }

  for (std::size_t i = 0; i < size / 2; ++i) {
    std::size_t even = 2 * i;
    std::size_t odd = 2 * i + 1;
    CHECK(mut map.remove(even) == none());
    CHECK(mut map.remove(odd) == some(i * 200 + 100));
    CHECK_EQ(map.size(), size / 2 - i - 1);
    CHECK(same_entries(map, cpy map));
  }

  // Test a tree with 2 semi-full levels and a tree with 3 levels.
  std2::map<std::size_t, std::size_t> map2{};
  for (std::size_t i = 1; i < MIN_INSERTS_HEIGHT_2; ++i) {
    mut map2.insert(i, i);
  }
  CHECK_EQ(map2.size(), MIN_INSERTS_HEIGHT_2 - 1);
  CHECK(same_entries(map2, cpy map2));
  mut map2.insert(0, 0);
  CHECK_EQ(map2.size(), MIN_INSERTS_HEIGHT_2);
  CHECK(same_entries(map2, cpy map2));
}

// The range tests. The original's `map.range((lo, hi))` is an iterator over
// the entries between two bounds. std2::map has no range(); the same
// entries are entries()[range_start(lo) .. range_end(hi)], with the two
// positions taken from lower_bound and upper_bound.

// One end of a key range, the original's std::ops::Bound.
enum class bound_kind { included, excluded, unbounded };

template<class K>
struct bound {
  bound_kind kind;
  K key;
};

template<class K>
bound<K> Included(K key) safe { return bound<K>{bound_kind::included, key}; }
template<class K>
bound<K> Excluded(K key) safe { return bound<K>{bound_kind::excluded, key}; }
template<class K>
bound<K> Unbounded() safe { return bound<K>{bound_kind::unbounded, K()}; }

template<class K>
std::size_t range_start(const std2::map<K, K>^ map, bound<K> lo) safe {
  if (lo.kind == bound_kind::included) return map.lower_bound(lo.key);
  if (lo.kind == bound_kind::excluded) return map.upper_bound(lo.key);
  return 0;
}

template<class K>
std::size_t range_end(const std2::map<K, K>^ map, bound<K> hi) safe {
  if (hi.kind == bound_kind::included) return map.upper_bound(hi.key);
  if (hi.kind == bound_kind::excluded) return map.lower_bound(hi.key);
  return map.size();
}

std2::vector<int> range_keys(const std2::map<int, int>^ map, bound<int> lo,
                             bound<int> hi) safe {
  std2::vector<int> keys{};
  std::size_t end = range_end(map, hi);
  for (std::size_t i = range_start(map, lo); i < end; ++i) {
    CHECK_EQ(map.entries()[i].key, map.entries()[i].value);
    mut keys.push_back(map.entries()[i].key);
  }
  return keys;
}

// The body shared by test_range_small and test_range_large, which differ in
// the original only in `size`.
void check_range_edges(const std2::map<int, int>^ map, int size) safe {
  std2::vector<int> all{};
  for (int i = 1; i <= size; ++i) {
    mut all.push_back(i);
  }
  std2::vector<int> first{};
  mut first.push_back(1);
  std2::vector<int> last{};
  mut last.push_back(size);
  std2::vector<int> empty{};
  bound<int> open = Unbounded<int>();

  CHECK(range_keys(map, Excluded(0), Excluded(size + 1)) == all);
  CHECK(range_keys(map, Excluded(0), Included(size + 1)) == all);
  CHECK(range_keys(map, Excluded(0), Included(size)) == all);
  CHECK(range_keys(map, Excluded(0), open) == all);
  CHECK(range_keys(map, Included(0), Excluded(size + 1)) == all);
  CHECK(range_keys(map, Included(0), Included(size + 1)) == all);
  CHECK(range_keys(map, Included(0), Included(size)) == all);
  CHECK(range_keys(map, Included(0), open) == all);
  CHECK(range_keys(map, Included(1), Excluded(size + 1)) == all);
  CHECK(range_keys(map, Included(1), Included(size + 1)) == all);
  CHECK(range_keys(map, Included(1), Included(size)) == all);
  CHECK(range_keys(map, Included(1), open) == all);
  CHECK(range_keys(map, open, Excluded(size + 1)) == all);
  CHECK(range_keys(map, open, Included(size + 1)) == all);
  CHECK(range_keys(map, open, Included(size)) == all);
  CHECK(range_keys(map, open, open) == all);

  CHECK(range_keys(map, Excluded(0), Excluded(1)) == empty);
  CHECK(range_keys(map, Excluded(0), Included(0)) == empty);
  CHECK(range_keys(map, Included(0), Included(0)) == empty);
  CHECK(range_keys(map, Included(0), Excluded(1)) == empty);
  CHECK(range_keys(map, open, Excluded(1)) == empty);
  CHECK(range_keys(map, open, Included(0)) == empty);
  CHECK(range_keys(map, Excluded(0), Excluded(2)) == first);
  CHECK(range_keys(map, Excluded(0), Included(1)) == first);
  CHECK(range_keys(map, Included(0), Excluded(2)) == first);
  CHECK(range_keys(map, Included(0), Included(1)) == first);
  CHECK(range_keys(map, Included(1), Excluded(2)) == first);
  CHECK(range_keys(map, Included(1), Included(1)) == first);
  CHECK(range_keys(map, open, Excluded(2)) == first);
  CHECK(range_keys(map, open, Included(1)) == first);
  CHECK(range_keys(map, Excluded(size - 1), Excluded(size + 1)) == last);
  CHECK(range_keys(map, Excluded(size - 1), Included(size + 1)) == last);
  CHECK(range_keys(map, Excluded(size - 1), Included(size)) == last);
  CHECK(range_keys(map, Excluded(size - 1), open) == last);
  CHECK(range_keys(map, Included(size), Excluded(size + 1)) == last);
  CHECK(range_keys(map, Included(size), Included(size + 1)) == last);
  CHECK(range_keys(map, Included(size), Included(size)) == last);
  CHECK(range_keys(map, Included(size), open) == last);
  CHECK(range_keys(map, Excluded(size), Excluded(size + 1)) == empty);
  CHECK(range_keys(map, Excluded(size), Included(size)) == empty);
  CHECK(range_keys(map, Excluded(size), open) == empty);
  CHECK(range_keys(map, Included(size + 1), Excluded(size + 1)) == empty);
  CHECK(range_keys(map, Included(size + 1), Included(size + 1)) == empty);
  CHECK(range_keys(map, Included(size + 1), open) == empty);
}

std2::map<int, int> identity_map(int from, int to) safe {
  std2::map<int, int> map{};
  for (int i = from; i < to; ++i) {
    mut map.insert(i, i);
  }
  return map;
}

std2::vector<int> ints(int from, int to) safe {
  std2::vector<int> v{};
  for (int i = from; i <= to; ++i) {
    mut v.push_back(i);
  }
  return v;
}

void test_range_small() safe {
  const int size = 4;
  std2::map<int, int> map = identity_map(1, size + 1);
  check_range_edges(map, size);

  CHECK(range_keys(map, Unbounded<int>(), Excluded(3)) == ints(1, 2));
  CHECK(range_keys(map, Included(3), Unbounded<int>()) == ints(3, 4));
  CHECK(range_keys(map, Included(2), Included(3)) == ints(2, 3));
}

// The original tests a tree with a root and 2 leaves around the single key
// in the root node; std2::map has no nodes, and the same ranges are read
// from its one vector.
void test_range_height_1() safe {
  std2::map<int, int> map = identity_map(0, (int)MIN_INSERTS_HEIGHT_1);
  const int middle = (int)MIN_INSERTS_HEIGHT_1 / 2;
  for (int root = middle - 2; root <= middle + 2; ++root) {
    CHECK(range_keys(map, Excluded(root), Excluded(root + 1)) == ints(1, 0));
    CHECK(range_keys(map, Excluded(root), Included(root + 1)) == ints(root + 1, root + 1));
    CHECK(range_keys(map, Included(root), Excluded(root + 1)) == ints(root, root));
    CHECK(range_keys(map, Included(root), Included(root + 1)) == ints(root, root + 1));

    CHECK(range_keys(map, Excluded(root - 1), Excluded(root)) == ints(1, 0));
    CHECK(range_keys(map, Included(root - 1), Excluded(root)) == ints(root - 1, root - 1));
    CHECK(range_keys(map, Excluded(root - 1), Included(root)) == ints(root, root));
    CHECK(range_keys(map, Included(root - 1), Included(root)) == ints(root - 1, root));
  }
}

void test_range_large() safe {
  const int size = 200;
  std2::map<int, int> map = identity_map(1, size + 1);
  check_range_edges(map, size);

  CHECK(range_keys(map, Unbounded<int>(), Included(100)) ==
        range_keys(map, Unbounded<int>(), Excluded(101)));
  CHECK(range_keys(map, Included(5), Included(8)) == ints(5, 8));
  CHECK(range_keys(map, Included(-1), Included(2)) == ints(1, 2));
}

void test_range_inclusive_max_value() safe {
  const std::size_t max = ~(std::size_t)0;
  std2::map<std::size_t, std::size_t> map{};
  mut map.insert(max, 0);
  std::size_t start = range_start(map, Included(max));
  std::size_t end = range_end(map, Included(max));
  CHECK_EQ(start, 0u);
  CHECK_EQ(end, 1u);
  CHECK_EQ(map.entries()[0].key, max);
  CHECK_EQ(map.entries()[0].value, 0u);
}

void test_range_equal_empty_cases() safe {
  std2::map<int, int> map = identity_map(0, 5);
  CHECK(range_keys(map, Included(2), Excluded(2)) == ints(1, 0));
  CHECK(range_keys(map, Excluded(2), Included(2)) == ints(1, 0));
}

void check_whole_range(const std2::map<unsigned, unsigned>^ map, unsigned size,
                       bound<unsigned> min, bound<unsigned> max) safe {
  std::size_t start = range_start(map, min);
  std::size_t end = range_end(map, max);
  CHECK_EQ(start, 0u);
  CHECK_EQ(end, (std::size_t)size);
  for (std::size_t i = start; i < end; ++i) {
    CHECK_EQ(map.entries()[i].key, (unsigned)i);
    CHECK_EQ(map.entries()[i].value, (unsigned)i);
  }
}

void test_range_1000() safe {
  const unsigned size = 1000;
  std2::map<unsigned, unsigned> map{};
  for (unsigned i = 0; i < size; ++i) {
    mut map.insert(i, i);
  }
  bound<unsigned> open = Unbounded<unsigned>();
  const unsigned zero = 0;

  check_whole_range(map, size, Included(zero), Excluded(size));
  check_whole_range(map, size, open, Excluded(size));
  check_whole_range(map, size, Included(zero), Included(size - 1));
  check_whole_range(map, size, open, Included(size - 1));
  check_whole_range(map, size, Included(zero), open);
  check_whole_range(map, size, open, open);
}

void test_range() safe {
  const int size = 200;
  std2::map<int, int> map = identity_map(0, size);

  for (int i = 0; i < size; ++i) {
    for (int j = i; j < size; ++j) {
      std::size_t start = range_start(map, Included(i));
      std::size_t end = range_end(map, Included(j));
      CHECK_EQ(end - start, (std::size_t)(j - i + 1));
      int expected = i;
      for (std::size_t at = start; at < end; ++at) {
        CHECK_EQ(map.entries()[at].key, expected);
        CHECK_EQ(map.entries()[at].value, expected);
        ++expected;
      }
    }
  }
}

int main() safe {
  test_iter();
  test_values_mut_mutation();
  test_iter_min_max();
  test_clone();
  test_range_small();
  test_range_height_1();
  test_range_large();
  test_range_inclusive_max_value();
  test_range_equal_empty_cases();
  test_range_1000();
  test_range();
  test_basic_large();
  test_basic_small();
  test_clear();
  test_zst();
  test_insert_remove_intertwined();
  return 0;
}
