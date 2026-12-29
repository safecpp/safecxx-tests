// The examples of spec/std2-guide/map.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: map_entry
void entry() safe {
  map_entry<int, string> e(1, string("one"));
  map_entry<int, string> copy = cpy e;
  mut copy.value.append("!");
  assert(e.key == 1 && e.value == "one");
  assert(copy.value == "one!");
}

// example: map
void construct() safe {
  map<string, int> ages;
  mut ages.insert(string("Grace"), 85);
  mut ages.insert(string("Ada"), 36);
  map<string, int> copy = cpy ages;
  mut copy.clear();
  assert(copy.empty());
  assert(format("{}", ages) == "{\"Ada\": 36, \"Grace\": 85}");

  map<int, string> digits = {{1, string("one")}, {2, string("two")}};
  assert(digits[2] == "two");
}

// example: map order setup
struct by_last_digits {
  int base;  // 10 for the last digit, 100 for the last two

  bool operator()(const self^, const int^ a, const int^ b) safe {
    return *a % self->base < *b % self->base;
  }
};

// example: map order
void ordered_map() safe {
  map<int, int, by_last_digits> m(by_last_digits{10});
  mut m.insert(19, 1);
  mut m.insert(21, 2);
  mut m.insert(39, 3);  // the same key as 19 in this order
  assert(format("{}", m) == "{21: 2, 19: 3}");
}

// example: size
void size() safe {
  map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  assert(m.size() == 2);
}

// example: empty
void empty() safe {
  map<int, int> m;
  assert(m.empty());
  mut m.insert(1, 10);
  assert(!m.empty());
}

// example: contains_key
void contains_key() safe {
  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  assert(ages.contains_key("Ada"));
  assert(!ages.contains_key("Grace"));
}

// example: get
void get_value() safe {
  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  int age = match (ages.get("Ada")) -> int {
    .some(a) => *a;
    .none => 0;
  };
  assert(age == 36);
  assert(ages.get("Grace").is_none());
}

// example: get_mut
void get_mut() safe {
  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  *(mut ages.get_mut("Ada")).or_panic() += 1;
  assert(ages["Ada"] == 37);
  assert((mut ages.get_mut("Grace")).is_none());
}

// example: operator[]
void subscript() safe {
  map<int, string> names;
  mut names.insert(1, string("one"));
  assert(names[1] == "one");
}

// example: first
void first() safe {
  map<int, string> names;
  assert(names.first().is_none());
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  assert(names.first().or_panic()->key == 1);
}

// example: last
void last() safe {
  map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  assert(names.last().or_panic()->value == "two");
}

// example: lower_bound
void lower_bound() safe {
  map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i * 10, i);
  int sum = 0;
  for (const map_entry<int, int>^ e : m.lower_bound(30))
    sum += e->key;
  assert(sum == 30 + 40);
}

// example: upper_bound
void upper_bound() safe {
  map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i * 10, i);
  int sum = 0;
  for (const map_entry<int, int>^ e : m.upper_bound(30))
    sum += e->key;
  assert(sum == 40);
}

// example: range
void range() safe {
  map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i * 10, i);
  int sum = 0;
  for (const map_entry<int, int>^ e : m.range(20, 40))
    sum += e->key;
  assert(sum == 20 + 30);
}

// example: key_comp
void key_comp() safe {
  map<int, int> m;
  const less<int>^ before = m.key_comp();
  assert((*before)(1, 2));
  assert(!(*before)(2, 1));
}

// example: operator==
void equal_maps() safe {
  map<int, int> a = {{1, 10}, {2, 20}};
  map<int, int> b = {{2, 20}, {1, 10}};
  assert(a == b);
  mut b.insert(1, 11);
  assert(a != b);
}

// example: insert
void insert() safe {
  map<string, int> ages;
  assert((mut ages.insert(string("Ada"), 36)).is_none());
  assert(mut ages.insert(string("Ada"), 37) == optional<int>(.some(36)));
  assert(ages.size() == 1 && ages["Ada"] == 37);
}

// example: try_insert
void try_insert() safe {
  map<string, int> ages;
  match (mut ages.try_insert(string("Ada"), 36)) {
    .ok(old)    => assert(old.is_none() && ages.size() == 1);
    .err(entry) => assert(entry.key == "Ada" && ages.empty());  // no memory
  };
}

// example: try_get_or_insert
void try_get_or_insert() safe {
  map<char, int> counts;
  for (char c : string_view("abca").slice()) {
    match (mut counts.try_get_or_insert(c, 0)) -> void {
      .ok(count)  => *count += 1;
      .err(entry) => assert(entry.key == c);  // no memory: nothing was added
    };
  }
  assert(counts['a'] == 2);
  assert(counts.try_clone().or_panic() == counts);
}

// example: get_or_insert
void get_or_insert() safe {
  map<char, int> counts;
  for (char c : [char; 4]{'d', 'a', 'd', 'a'})
    *mut counts.get_or_insert(c, 0) += 1;
  assert(counts['d'] == 2 && counts['a'] == 2);
}

// example: remove
void remove() safe {
  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  assert(mut ages.remove("Ada") == optional<int>(.some(36)));
  assert((mut ages.remove("Ada")).is_none());
}

// example: pop_first
void pop_first() safe {
  map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  map_entry<int, string> e = (mut names.pop_first()).or_panic();
  assert(e.key == 1 && e.value == "one");
  assert(names.size() == 1);
}

// example: pop_last
void pop_last() safe {
  map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  map_entry<int, string> e = (mut names.pop_last()).or_panic();
  assert(e.key == 2 && e.value == "two");
}

// example: clear
void clear() safe {
  map<int, int> m;
  mut m.insert(1, 10);
  mut m.clear();
  assert(m.empty());
}

// example: retain
void retain() safe {
  map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i, i * 10);
  mut m.retain([](const int^ key, int^ value) safe {
    *value += 1;
    return *key % 2 == 0;
  });
  assert(format("{}", m) == "{2: 21, 4: 41}");
}

// example: iter
void iter() safe {
  map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  string all;
  for (const map_entry<int, string>^ e : names.iter())
    mut all.append(e->value.str());
  assert(all == "onetwo");

  string backwards;
  for (const map_entry<int, string>^ e : views::reverse(names.iter()))
    mut backwards.append(e->value.str());
  assert(backwards == "twoone");
}

// example: keys
void keys() safe {
  map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  int digits = 0;
  for (const int^ k : names.keys())
    digits = digits * 10 + *k;
  assert(digits == 12);
}

// example: values
void values() safe {
  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  mut ages.insert(string("Grace"), 85);
  int sum = 0;
  for (const int^ age : ages.values())
    sum += *age;
  assert(sum == 121);
}

// example: for_each
void for_each_entry() safe {
  map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  mut m.for_each([](const int^ key, int^ value) safe { *value += *key; });
  assert(format("{}", m) == "{1: 11, 2: 22}");
}

// example: into_iter
void into_iter() safe {
  map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  vector<string> values;
  for (map_entry<int, string> e : (rel names).into_iter())
    mut values.push_back(rel e.value);
  assert(values[0] == "one" && values[1] == "two");
}

// example: key_view
void string_views() safe {
  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  string_view name = "Ada";
  assert(ages[name] == 36);   // no string is made
  assert(ages["Ada"] == 36);  // nor here
}

// example: key_view own setup
struct user {
  int id;
  string name;

  bool operator<(const self^, const user^ rhs) safe { return self->id < rhs->id; }
};

template<>
struct std2::key_view<user> {
  using type = int;
  static int of(const user^ u) noexcept safe { return u->id; }
};

// example: key_view own
void own_view() safe {
  map<user, string> rooms;
  mut rooms.insert(user{7, string("Ada")}, string("B12"));
  assert(rooms[7] == "B12");
  assert(rooms.get(8).is_none());
}
// end

int main() {
  try_insert(); try_get_or_insert();
  entry(); construct(); ordered_map(); size(); empty(); contains_key(); get_value();
  get_mut(); subscript(); first(); last(); lower_bound(); upper_bound(); range();
  key_comp(); equal_maps(); insert(); get_or_insert(); remove(); pop_first();
  pop_last(); clear(); retain(); iter(); keys(); values(); for_each_entry();
  into_iter(); string_views(); own_view();
}
