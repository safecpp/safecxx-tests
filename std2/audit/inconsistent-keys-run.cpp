// The containers and sort stay memory-safe when a key's equal, ordered or
// hashable impl is inconsistent: the answers are wrong, but nothing is read
// or freed out of bounds, as Rust promises for BTreeMap and HashMap. The
// keys here hold a cell that each comparison and hash advances, so no two
// calls agree, and a key's hash changes while it is in the container.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using namespace std2;

// A value with a counter that every comparison and hash steps.
struct chaos {
  int value;
  cell<unsigned> calls;

  explicit chaos(int v) safe : value(v), calls(0u) { }

  unsigned step(const self^) safe {
    unsigned n = self->calls.get() * 1103515245u + 12345u;
    self->calls.set(n);
    return n >> 16;
  }
};

impl chaos : cloneable {
  chaos clone(const self^) safe override { return chaos(self->value); }
};

impl chaos : equal {
  bool eq(const self^, const chaos^ rhs) safe override {
    return (self.step() ^ rhs.step()) % 3 == 0;
  }
};

impl chaos : ordered {
  ordering cmp(const self^, const chaos^ rhs) safe override {
    switch ((self.step() + rhs.step()) % 3) {
      case 0: return ordering::less;
      case 1: return ordering::equal;
      default: return ordering::greater;
    }
  }
};

impl chaos : hashable {
  std::size_t hash(const self^) safe override { return self.step(); }
};

constexpr int N = 300;

void ordered_map() safe {
  map<chaos, int> m{};
  for (int i = 0; i < N; ++i) mut m.insert(chaos(i), i);
  for (int i = 0; i < N; ++i) {
    chaos k(i);
    (void)m.contains_key(^const k);
    (void)m.get(^const k);
    if (i % 2 == 0) (void)(mut m.remove(^const k));
  }
  std::size_t seen = 0;
  for (const map_entry<chaos, int>^ e : m) { (void)e->value; ++seen; }
  CHECK_EQ(seen, m.size());
  // A clone inserts the keys again, under the same broken order, so its
  // size may differ; it is iterated, consumed and dropped all the same.
  map<chaos, int> copy = clone(^const m);
  std::size_t expected = copy.size();
  std::size_t consumed = 0;
  for (map_entry<chaos, int> e : rel copy) { (void)e.value; ++consumed; }
  CHECK_EQ(consumed, expected);
}

void ordered_set() safe {
  set<chaos> s{};
  for (int i = 0; i < N; ++i) mut s.insert(chaos(i));
  for (int i = 0; i < N; i += 3) {
    chaos k(i);
    (void)s.contains(^const k);
    (void)(mut s.remove(^const k));
  }
  std::size_t seen = 0;
  for (const chaos^ k : s) { (void)k->value; ++seen; }
  CHECK_EQ(seen, s.size());
}

void hash_map() safe {
  unordered_map<chaos, int> m{};
  for (int i = 0; i < N; ++i) mut m.insert(chaos(i), i);
  for (int i = 0; i < N; ++i) {
    chaos k(i);
    (void)m.contains_key(^const k);
    if (i % 2 == 1) (void)(mut m.remove(^const k));
  }
  std::size_t seen = 0;
  for (const map_entry<chaos, int>^ e : m) { (void)e->value; ++seen; }
  CHECK_EQ(seen, m.size());
  unordered_map<chaos, int> copy = clone(^const m);
  std::size_t in_copy = 0;
  for (const map_entry<chaos, int>^ e : copy) { (void)e->value; ++in_copy; }
  CHECK_EQ(in_copy, copy.size());
}

void hash_set() safe {
  unordered_set<chaos> s{};
  for (int i = 0; i < N; ++i) mut s.insert(chaos(i));
  for (int i = 0; i < N; i += 2) {
    chaos k(i);
    (void)(mut s.remove(^const k));
  }
  std::size_t seen = 0;
  for (const chaos^ k : s) { (void)k->value; ++seen; }
  CHECK_EQ(seen, s.size());
}

void sorting() safe {
  vector<chaos> v{};
  for (int i = 0; i < N; ++i) mut v.push_back(chaos(i));
  sort(mut v.slice());
  CHECK_EQ(v.size(), static_cast<std::size_t>(N));
  // Every value is still there exactly once.
  vector<int> values{};
  for (const chaos^ c : v) mut values.push_back(c->value);
  sort(mut values.slice());
  for (int i = 0; i < N; ++i) CHECK_EQ(values[i], i);
  (void)binary_search(v.slice(), ^const v[0]);
  (void)find(v.slice(), ^const v[1]);
}

int main() safe {
  ordered_map();
  ordered_set();
  hash_map();
  hash_set();
  sorting();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
