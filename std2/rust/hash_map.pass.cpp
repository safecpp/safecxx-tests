// Translated from rust-lang/rust library/std/src/collections/hash/map/tests.rs
// at commit 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// 14 of the file's 52 tests are translated. Not translated:
//   - capacity guarantees std2 does not make (capacity, shrink_to_fit,
//     try_reserve): test_zero_capacities, test_reserve_shrink_to_fit,
//     test_capacity_not_less_than_len, test_try_reserve
//   - std2::unordered_map has no such function (entry API, remove_entry,
//     keys / values and their owning forms, ==, formatting, operator[],
//     extend, from an array): test_empty_entry, test_remove_entry, test_keys,
//     test_values, test_values_mut, test_into_keys, test_into_values,
//     test_eq, test_show, test_index, test_index_nonexistent, test_entry,
//     test_entry_take_doesnt_corrupt, test_extend_ref,
//     test_occupied_entry_key, test_vacant_entry_key, from_array
//   - iterator adaptors, collect, Drain, retain, extract_if, consuming
//     iteration: test_into_iter_drops, test_empty_iter, test_from_iter,
//     test_size_hint, test_iter_len, test_mut_size_hint, test_iter_mut_len,
//     test_retain, and the extract_if tests empty, consuming_nothing,
//     consuming_all, mutating_and_keeping, mutating_and_removing
//   - unwinding: drop_panic_leak, pred_panic_leak, pred_panic_reuse
//   - random hashing state and const evaluation: const_with_hasher
// Where the original builds a map with HashMap::with_capacity(n), the
// translation constructs it and calls reserve(n).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void test_create_capacity_zero() safe {
  std2::unordered_map<int, int> m{};
  mut m.reserve(0);

  CHECK(mut m.insert(1, 1).is_none());

  int one = 1;
  int zero = 0;
  CHECK(m.contains_key(one));
  CHECK(!m.contains_key(zero));
}

void test_insert() safe {
  std2::unordered_map<int, int> m{};
  CHECK_EQ(m.size(), 0u);
  CHECK(mut m.insert(1, 2).is_none());
  CHECK_EQ(m.size(), 1u);
  CHECK(mut m.insert(2, 4).is_none());
  CHECK_EQ(m.size(), 2u);
  int one = 1;
  int two = 2;
  CHECK_EQ(*m.get(one).or_panic(), 2);
  CHECK_EQ(*m.get(two).or_panic(), 4);
}

void test_clone() safe {
  std2::unordered_map<int, int> m{};
  CHECK_EQ(m.size(), 0u);
  CHECK(mut m.insert(1, 2).is_none());
  CHECK_EQ(m.size(), 1u);
  CHECK(mut m.insert(2, 4).is_none());
  CHECK_EQ(m.size(), 2u);
  std2::unordered_map<int, int> m2 = cpy m;
  int one = 1;
  int two = 2;
  CHECK_EQ(*m2.get(one).or_panic(), 2);
  CHECK_EQ(*m2.get(two).or_panic(), 4);
  CHECK_EQ(m2.size(), 2u);
}

// The original's thread-local DROP_VECTOR: how many Droppables with each k
// are alive.
inline const std2::atomic<int> DROP_VECTOR[200] { };

struct Droppable {
  std::size_t k;

  explicit Droppable(std::size_t k) safe : k(k) {
    DROP_VECTOR[k].fetch_add(1);
  }

  Droppable(Droppable const^ rhs) safe : k(rhs->k) {
    DROP_VECTOR[k].fetch_add(1);
  }

  ~Droppable() safe {
    DROP_VECTOR[k].fetch_sub(1);
  }

  bool operator==(self const^, Droppable const^ rhs) safe { return self->k == rhs->k; }
};

template<>
struct std2::hash<Droppable> {
  std::size_t operator()(self, const Droppable^ d) noexcept safe {
    return std2::hash<std::size_t>()(d->k);
  }
};

void test_drops() safe {
  for (std::size_t i = 0; i < 200; ++i) DROP_VECTOR[i].store(0);

  {
    std2::unordered_map<Droppable, Droppable> m{};

    for (std::size_t i = 0; i < 200; ++i) {
      CHECK_EQ(DROP_VECTOR[i].load(), 0);
    }

    for (std::size_t i = 0; i < 100; ++i) {
      Droppable d1(i);
      Droppable d2(i + 100);
      mut m.insert(rel d1, rel d2);
    }

    for (std::size_t i = 0; i < 200; ++i) {
      CHECK_EQ(DROP_VECTOR[i].load(), 1);
    }

    for (std::size_t i = 0; i < 50; ++i) {
      Droppable k(i);
      std2::optional<Droppable> v = mut m.remove(k);

      CHECK(v.is_some());

      CHECK_EQ(DROP_VECTOR[i].load(), 1);
      CHECK_EQ(DROP_VECTOR[i + 100].load(), 1);
    }

    for (std::size_t i = 0; i < 50; ++i) {
      CHECK_EQ(DROP_VECTOR[i].load(), 0);
      CHECK_EQ(DROP_VECTOR[i + 100].load(), 0);
    }

    for (std::size_t i = 50; i < 100; ++i) {
      CHECK_EQ(DROP_VECTOR[i].load(), 1);
      CHECK_EQ(DROP_VECTOR[i + 100].load(), 1);
    }
  }

  for (std::size_t i = 0; i < 200; ++i) {
    CHECK_EQ(DROP_VECTOR[i].load(), 0);
  }
}

void test_empty_remove() safe {
  std2::unordered_map<int, bool> m{};
  int zero = 0;
  CHECK(mut m.remove(zero).is_none());
}

void test_lots_of_insertions() safe {
  std2::unordered_map<int, int> m{};

  // Try this a few times to make sure we never screw up the hashmap's
  // internal state.
  const int loops = 10;
  for (int n = 0; n < loops; ++n) {
    CHECK(m.empty());

    const int count = 1001;

    for (int i = 1; i < count; ++i) {
      CHECK(mut m.insert(i, i).is_none());

      for (int j = 1; j <= i; ++j) {
        std2::optional<const int^> r = m.get(j);
        CHECK_EQ(*(rel r).or_panic(), j);
      }

      for (int j = i + 1; j < count; ++j) {
        std2::optional<const int^> r = m.get(j);
        CHECK(r.is_none());
      }
    }

    for (int i = count; i < 2 * count; ++i) {
      CHECK(!m.contains_key(i));
    }

    // remove forwards
    for (int i = 1; i < count; ++i) {
      CHECK(mut m.remove(i).is_some());

      for (int j = 1; j <= i; ++j) {
        CHECK(!m.contains_key(j));
      }

      for (int j = i + 1; j < count; ++j) {
        CHECK(m.contains_key(j));
      }
    }

    for (int i = 1; i < count; ++i) {
      CHECK(!m.contains_key(i));
    }

    for (int i = 1; i < count; ++i) {
      CHECK(mut m.insert(i, i).is_none());
    }

    // remove backwards
    for (int i = count - 1; i >= 1; --i) {
      CHECK(mut m.remove(i).is_some());

      for (int j = i; j < count; ++j) {
        CHECK(!m.contains_key(j));
      }

      for (int j = 1; j < i; ++j) {
        CHECK(m.contains_key(j));
      }
    }
  }
}

void test_find_mut() safe {
  std2::unordered_map<int, int> m{};
  CHECK(mut m.insert(1, 12).is_none());
  CHECK(mut m.insert(2, 8).is_none());
  CHECK(mut m.insert(5, 14).is_none());
  int new_ = 100;
  int five = 5;
  match(mut m.get_mut(five)) {
    .none => std2::panic("none");
    .some(x) => void(*x = new_);
  };
  CHECK_EQ(*m.get(five).or_panic(), new_);
}

void test_insert_overwrite() safe {
  std2::unordered_map<int, int> m{};
  int one = 1;
  CHECK(mut m.insert(1, 2).is_none());
  CHECK_EQ(*m.get(one).or_panic(), 2);
  CHECK(!mut m.insert(1, 3).is_none());
  CHECK_EQ(*m.get(one).or_panic(), 3);
}

void test_insert_conflicts() safe {
  std2::unordered_map<int, int> m{};
  mut m.reserve(4);
  int one = 1;
  int five = 5;
  int nine = 9;
  CHECK(mut m.insert(1, 2).is_none());
  CHECK(mut m.insert(5, 3).is_none());
  CHECK(mut m.insert(9, 4).is_none());
  CHECK_EQ(*m.get(nine).or_panic(), 4);
  CHECK_EQ(*m.get(five).or_panic(), 3);
  CHECK_EQ(*m.get(one).or_panic(), 2);
}

void test_conflict_remove() safe {
  std2::unordered_map<int, int> m{};
  mut m.reserve(4);
  int one = 1;
  int five = 5;
  int nine = 9;
  CHECK(mut m.insert(1, 2).is_none());
  CHECK_EQ(*m.get(one).or_panic(), 2);
  CHECK(mut m.insert(5, 3).is_none());
  CHECK_EQ(*m.get(one).or_panic(), 2);
  CHECK_EQ(*m.get(five).or_panic(), 3);
  CHECK(mut m.insert(9, 4).is_none());
  CHECK_EQ(*m.get(one).or_panic(), 2);
  CHECK_EQ(*m.get(five).or_panic(), 3);
  CHECK_EQ(*m.get(nine).or_panic(), 4);
  CHECK(mut m.remove(one).is_some());
  CHECK_EQ(*m.get(nine).or_panic(), 4);
  CHECK_EQ(*m.get(five).or_panic(), 3);
}

void test_is_empty() safe {
  std2::unordered_map<int, int> m{};
  mut m.reserve(4);
  int one = 1;
  CHECK(mut m.insert(1, 2).is_none());
  CHECK(!m.empty());
  CHECK(mut m.remove(one).is_some());
  CHECK(m.empty());
}

void test_remove() safe {
  std2::unordered_map<int, int> m{};
  int one = 1;
  mut m.insert(1, 2);
  CHECK(mut m.remove(one) == std2::optional<int>(.some(2)));
  CHECK(mut m.remove(one) == std2::optional<int>(.none));
}

void test_iterate() safe {
  std2::unordered_map<unsigned, unsigned> m{};
  mut m.reserve(4);
  for (unsigned i = 0; i < 32; ++i) {
    CHECK(mut m.insert(i, i * 2).is_none());
  }
  CHECK_EQ(m.size(), 32u);

  unsigned observed = 0;

  auto it = m.iter();
  for (;;) {
    auto e = mut it.next();
    if (e.is_none()) break;
    const std2::map_entry<unsigned, unsigned>^ entry = (rel e).or_panic();
    CHECK_EQ(entry->value, entry->key * 2);
    observed |= 1u << entry->key;
  }
  CHECK_EQ(observed, 0xFFFFFFFFu);
}

void test_find() safe {
  std2::unordered_map<int, int> m{};
  int one = 1;
  CHECK(m.get(one).is_none());
  mut m.insert(1, 2);
  int found = match(m.get(one)) -> int {
    .none => std2::panic("none");
    .some(v) => *v;
  };
  CHECK_EQ(found, 2);
}

int main() safe {
  test_create_capacity_zero();
  test_insert();
  test_clone();
  test_drops();
  test_empty_remove();
  test_lots_of_insertions();
  test_find_mut();
  test_insert_overwrite();
  test_insert_conflicts();
  test_conflict_remove();
  test_is_empty();
  test_remove();
  test_iterate();
  test_find();
  return 0;
}
