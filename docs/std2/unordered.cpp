// The examples of spec/std2-guide/unordered.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: unordered_map
void make_map() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  unordered_map<string, int> copy = cpy ages;
  mut copy.insert(string("Grace"), 85);
  assert(ages.size() == 1 && copy.size() == 2);
}

// example: unordered_map::size
void map_size() safe {
  unordered_map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  assert(m.size() == 2);
}

// example: unordered_map::empty
void map_empty() safe {
  unordered_map<int, int> m;
  assert(m.empty());
  mut m.insert(1, 10);
  assert(!m.empty());
}

// example: unordered_map::contains_key
void map_contains_key() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  assert(ages.contains_key("Ada"));
  assert(!ages.contains_key("Grace"));
}

// example: unordered_map::get
void map_get() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  int age = match (ages.get("Ada")) -> int {
    .some(a) => *a;
    .none => 0;
  };
  assert(age == 36);
  assert(ages.get("Grace").is_none());
}

// example: unordered_map::get_mut
void map_get_mut() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  *(mut ages.get_mut("Ada")).or_panic() += 1;
  assert(ages["Ada"] == 37);
  assert((mut ages.get_mut("Grace")).is_none());
}

// example: unordered_map::operator[]
void map_subscript() safe {
  unordered_map<int, string> names;
  mut names.insert(1, string("one"));
  assert(names[1] == "one");
}

// example: unordered_map::operator==
void equal_maps() safe {
  unordered_map<int, int> a = {{1, 10}, {2, 20}};
  unordered_map<int, int> b = {{2, 20}, {1, 10}};
  assert(a == b);
  mut b.insert(1, 11);
  assert(a != b);
}

// example: unordered_map::insert
void map_insert() safe {
  unordered_map<string, int> ages;
  assert((mut ages.insert(string("Ada"), 36)).is_none());
  assert(mut ages.insert(string("Ada"), 37) == optional<int>(.some(36)));
  assert(ages.size() == 1 && ages["Ada"] == 37);
}

// example: unordered_map::try_insert
void map_try_insert() safe {
  unordered_map<string, int> ages;
  match (mut ages.try_insert(string("Ada"), 36)) {
    .ok(old)    => assert(old.is_none() && ages.size() == 1);
    .err(entry) => assert(entry.key == "Ada" && ages.empty());  // no memory
  };
}

// example: unordered_set::try_insert
void set_try_insert() safe {
  unordered_set<int> seen;
  assert((mut seen.try_insert(7)).or_panic());
  assert(!(mut seen.try_insert(7)).or_panic());  // already there
  assert(seen.size() == 1);
}

// example: unordered_map::try_get_or_insert
void map_try_get_or_insert() safe {
  unordered_map<char, int> counts;
  if (mut counts.try_reserve(16)) assert(counts.bucket_count() >= 16);
  for (char c : string_view("abca").slice()) {
    match (mut counts.try_get_or_insert(c, 0)) -> void {
      .ok(count)  => *count += 1;
      .err(entry) => assert(entry.key == c);  // no memory: nothing was added
    };
  }
  assert(counts['a'] == 2);
  assert(counts.try_clone().or_panic() == counts);
}

// example: unordered_set::try_clone
void set_try_clone() safe {
  unordered_set<int> seen;
  assert(mut seen.try_reserve(16));
  mut seen.insert(7);
  unordered_set<int> copy = seen.try_clone().or_panic();
  assert(copy.contains(7) && copy.size() == 1);
}

// example: unordered_map::get_or_insert
void map_get_or_insert() safe {
  unordered_map<char, int> counts;
  for (char c : [char; 4]{'d', 'a', 'd', 'd'})
    *mut counts.get_or_insert(c, 0) += 1;
  assert(counts['d'] == 3 && counts['a'] == 1);
}

// example: unordered_map::reserve
void map_reserve() safe {
  unordered_map<int, int> m;
  mut m.reserve(100);
  assert(m.empty() && m.bucket_count() >= 100);
}

// example: unordered_map::remove
void map_remove() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  assert(mut ages.remove("Ada") == optional<int>(.some(36)));
  assert((mut ages.remove("Ada")).is_none());
}

// example: unordered_map::clear
void map_clear() safe {
  unordered_map<int, int> m;
  mut m.insert(1, 10);
  std::size_t buckets = m.bucket_count();
  mut m.clear();
  assert(m.empty() && m.bucket_count() == buckets);
}

// example: unordered_map::retain
void map_retain() safe {
  unordered_map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i, i * 10);
  mut m.retain([](const int^ key, int^ value) safe {
    *value += 1;
    return *key % 2 == 0;
  });
  assert(m.size() == 2 && m[2] == 21 && m[4] == 41);
}

// example: unordered_map::iter
void map_iter() safe {
  unordered_map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  int keys = 0;
  int values = 0;
  for (const map_entry<int, int>^ e : m.iter()) {
    keys += e->key;
    values += e->value;
  }
  assert(keys == 3 && values == 30);
}

// example: unordered_map::keys
void map_keys() safe {
  unordered_map<int, int> m;
  mut m.insert(2, 20);
  mut m.insert(1, 10);
  set<int> sorted;
  for (const int^ k : m.keys())
    mut sorted.insert(*k);
  assert(format("{}", sorted) == "{1, 2}");
}

// example: unordered_map::values
void map_values() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  mut ages.insert(string("Grace"), 85);
  int sum = 0;
  for (const int^ age : ages.values())
    sum += *age;
  assert(sum == 121);
}

// example: unordered_map::for_each
void map_for_each() safe {
  unordered_map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  mut m.for_each([](const int^ key, int^ value) safe { *value += *key; });
  assert(m[1] == 11 && m[2] == 22);
}

// example: unordered_map::into_iter
void map_into_iter() safe {
  unordered_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  mut ages.insert(string("Grace"), 85);
  vector<string> names;
  for (map_entry<string, int> e : (rel ages).into_iter())
    mut names.push_back(rel e.key);
  sort(mut names.slice());
  assert(names[0] == "Ada" && names[1] == "Grace");
}

// example: unordered_map::bucket_count
void map_bucket_count() safe {
  unordered_map<int, int> m;
  assert(m.bucket_count() == 0);
  for (int i = 0; i < 20; ++i)
    mut m.insert(i, i);
  assert(m.bucket_count() >= 20);
}

// example: unordered_map::hash_function setup
struct seeded {
  std::size_t seed;

  std::size_t operator()(const self^, const int^ key) safe {
    return hash<std::size_t>()(static_cast<std::size_t>(*key) ^ self->seed);
  }
};

// example: unordered_map::hash_function
void map_hash_function() safe {
  unordered_map<int, int, seeded> m(seeded{12345});
  mut m.insert(1, 10);
  assert(m[1] == 10);
  assert(m.hash_function()->seed == 12345);
}

// example: unordered_set
void make_set() safe {
  unordered_set<int> s;
  mut s.insert(1);
  unordered_set<int> copy = cpy s;
  mut copy.insert(2);
  assert(s.size() == 1 && copy.size() == 2);

  unordered_set<int> five = to<unordered_set<int>>(views::iota(0, 5));
  assert(five == unordered_set<int>{0, 1, 2, 3, 4});
}

// example: unordered_set::size
void set_size() safe {
  unordered_set<int> s;
  mut s.insert(5);
  mut s.insert(5);
  assert(s.size() == 1);
}

// example: unordered_set::empty
void set_empty() safe {
  unordered_set<int> s;
  assert(s.empty());
  mut s.insert(5);
  assert(!s.empty());
}

// example: unordered_set::contains
void set_contains() safe {
  unordered_set<string> names;
  mut names.insert(string("Ada"));
  assert(names.contains("Ada"));
  assert(!names.contains("Grace"));
}

// example: unordered_set::operator==
void equal_sets() safe {
  unordered_set<int> a = {1, 2};
  unordered_set<int> b = {2, 1};
  assert(a == b);
  mut b.insert(3);
  assert(a != b);
}

// example: unordered_set::is_subset
void set_is_subset() safe {
  unordered_set<int> small = to<unordered_set<int>>(views::iota(1, 3));
  unordered_set<int> large = to<unordered_set<int>>(views::iota(1, 6));
  assert(small.is_subset(large));
  assert(!large.is_subset(small));
}

// example: unordered_set::is_superset
void set_is_superset() safe {
  unordered_set<int> small = to<unordered_set<int>>(views::iota(1, 3));
  unordered_set<int> large = to<unordered_set<int>>(views::iota(1, 6));
  assert(large.is_superset(small));
}

// example: unordered_set::is_disjoint
void set_is_disjoint() safe {
  unordered_set<int> low = to<unordered_set<int>>(views::iota(1, 4));
  unordered_set<int> high = to<unordered_set<int>>(views::iota(4, 7));
  assert(low.is_disjoint(high));
  mut high.insert(3);
  assert(!low.is_disjoint(high));
}

// example: unordered_set::insert
void set_insert() safe {
  unordered_set<string> names;
  assert(mut names.insert(string("Ada")));
  assert(!mut names.insert(string("Ada")));
  assert(names.size() == 1);
}

// example: unordered_set::reserve
void set_reserve() safe {
  unordered_set<int> s;
  mut s.reserve(100);  // the next 100 keys fit without growing
  assert(s.empty());
}

// example: unordered_set::remove
void set_remove() safe {
  unordered_set<string> names;
  mut names.insert(string("Ada"));
  assert(mut names.remove("Ada"));
  assert(!mut names.remove("Ada"));
}

// example: unordered_set::clear
void set_clear() safe {
  unordered_set<int> s;
  mut s.insert(5);
  mut s.clear();
  assert(s.empty());
}

// example: unordered_set::retain
void set_retain() safe {
  unordered_set<int> s = to<unordered_set<int>>(views::iota(1, 7));
  mut s.retain([](const int^ k) safe { return *k % 2 == 0; });
  assert(s.size() == 3 && s.contains(4) && !s.contains(5));
}

// example: unordered_set::iter
void set_iter() safe {
  unordered_set<int> s = to<unordered_set<int>>(views::iota(1, 4));
  int sum = 0;
  for (const int^ k : s.iter())
    sum += *k;
  assert(sum == 6);
}

// example: unordered_set::into_iter
void set_into_iter() safe {
  unordered_set<string> names;
  mut names.insert(string("Ada"));
  mut names.insert(string("Grace"));
  std::size_t letters = 0;
  for (string name : (rel names).into_iter())
    letters += name.size();
  assert(letters == 8);
}

// example: unordered_set::hash_function
void set_hash_function() safe {
  unordered_set<int, seeded> s(seeded{12345});
  mut s.insert(1);
  assert(s.contains(1));
  assert(s.hash_function()->seed == 12345);
}

// example: unordered_set::bucket_count
void set_bucket_count() safe {
  unordered_set<int> s;
  assert(s.bucket_count() == 0);
  mut s.insert(1);
  assert(s.bucket_count() > 0);
}

// example: hash
void hash_keys() safe {
  string a("key");
  string_view b = "key";
  assert(hash<string>()(a) == hash<string_view>()(b));
  assert(hash<int>()(1) != hash<int>()(2));
}

// example: hash own setup
struct point {
  int x;
  int y;

  bool operator==(const self^, const point^ rhs) safe {
    return self->x == rhs->x && self->y == rhs->y;
  }
};

impl point : hashable {
  std::size_t hash(const self^) safe override {
    return impl<(int, int), hashable>::hash((self->x, self->y));
  }
};

// example: hash own
void own_key() safe {
  unordered_set<point> seen;
  mut seen.insert(point{1, 2});
  assert(seen.contains(point{1, 2}));
  assert(!seen.contains(point{2, 1}));
}
// end

int main() {
  map_try_insert(); set_try_insert(); map_try_get_or_insert(); set_try_clone();
  make_map(); map_size(); map_empty(); map_contains_key(); map_get(); map_get_mut();
  map_subscript(); equal_maps(); map_insert(); map_get_or_insert(); map_reserve();
  map_remove(); map_clear(); map_retain(); map_iter(); map_keys(); map_values();
  map_for_each(); map_into_iter(); map_bucket_count(); map_hash_function(); make_set();
  set_size(); set_empty(); set_contains(); equal_sets(); set_is_subset();
  set_is_superset(); set_is_disjoint(); set_insert(); set_reserve(); set_remove();
  set_clear(); set_retain(); set_iter(); set_into_iter(); set_hash_function();
  set_bucket_count();
  hash_keys(); own_key();
}
