// The examples of spec/std2-guide/flat-map.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: flat_map
void construct() safe {
  flat_map<string, int> ages;
  mut ages.insert(string("Grace"), 85);
  mut ages.insert(string("Ada"), 36);
  flat_map<string, int> copy = cpy ages;
  mut copy.clear();
  assert(copy.empty());
  assert(format("{}", ages) == "{\"Ada\": 36, \"Grace\": 85}");

  flat_map<int, string> digits = {{1, string("one")}, {2, string("two")}};
  assert(digits[2] == "two");
}

// example: flat_map order setup
struct by_last_digits {
  int base;  // 10 for the last digit, 100 for the last two

  bool operator()(const self^, const int^ a, const int^ b) safe {
    return *a % self->base < *b % self->base;
  }
};

// example: flat_map order
void ordered_map() safe {
  flat_map<int, int, by_last_digits> m(by_last_digits{10});
  mut m.insert(19, 1);
  mut m.insert(21, 2);
  mut m.insert(39, 3);  // the same key as 19 in this order
  assert(format("{}", m) == "{21: 2, 19: 3}");
}

// example: size
void size() safe {
  flat_map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  assert(m.size() == 2);
}

// example: empty
void empty() safe {
  flat_map<int, int> m;
  assert(m.empty());
  mut m.insert(1, 10);
  assert(!m.empty());
}

// example: contains_key
void contains_key() safe {
  flat_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  assert(ages.contains_key("Ada"));
  assert(!ages.contains_key("Grace"));
}

// example: get
void get_value() safe {
  flat_map<string, int> ages;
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
  flat_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  *(mut ages.get_mut("Ada")).or_panic() += 1;
  assert(ages["Ada"] == 37);
  assert((mut ages.get_mut("Grace")).is_none());
}

// example: operator[]
void subscript() safe {
  flat_map<int, string> names;
  mut names.insert(1, string("one"));
  assert(names[1] == "one");
}

// example: first
void first() safe {
  flat_map<int, string> names;
  assert(names.first().is_none());
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  assert(names.first().or_panic()->key == 1);
}

// example: last
void last() safe {
  flat_map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  assert(names.last().or_panic()->value == "two");
}

// example: entries
void entries() safe {
  flat_map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  const [map_entry<int, string>; dyn]^ all = names.entries();
  assert((*all)~length == 2);
  assert(all[0].key == 1 && all[1].value == "two");
}

// example: lower_bound
void lower_bound() safe {
  flat_map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i * 10, i);
  assert(m.lower_bound(30) == 2);  // the position of 30
  assert(m.lower_bound(25) == 2);  // the next larger key is 30
  assert(m.lower_bound(99) == m.size());
}

// example: upper_bound
void upper_bound() safe {
  flat_map<int, int> m;
  for (int i = 1; i <= 4; ++i)
    mut m.insert(i * 10, i);
  int sum = 0;  // of the keys from 20 to 30
  for (std::size_t i = m.lower_bound(20); i < m.upper_bound(30); ++i)
    sum += m.entries()[i].key;
  assert(sum == 20 + 30);
}

// example: key_comp
void key_comp() safe {
  flat_map<int, int> m;
  const less<int>^ before = m.key_comp();
  assert((*before)(1, 2));
  assert(!(*before)(2, 1));
}

// example: operator==
void equal_maps() safe {
  flat_map<int, int> a = {{1, 10}, {2, 20}};
  flat_map<int, int> b = {{2, 20}, {1, 10}};
  assert(a == b);
  mut b.insert(1, 11);
  assert(a != b);
}

// example: insert
void insert() safe {
  flat_map<string, int> ages;
  assert((mut ages.insert(string("Ada"), 36)).is_none());
  assert(mut ages.insert(string("Ada"), 37) == optional<int>(.some(36)));
  assert(ages.size() == 1 && ages["Ada"] == 37);
}

// example: try_insert
void try_insert() safe {
  flat_map<int, int> squares;
  assert((mut squares.try_insert(3, 9)).or_panic().is_none());
  assert((mut squares.try_insert(3, 10)).or_panic().or_panic() == 9);  // the old value
  assert(squares.size() == 1 && squares[3] == 10);
}

// example: try_get_or_insert
void try_get_or_insert() safe {
  flat_map<int, int> squares;
  *(mut squares.try_get_or_insert(3, 0)).or_panic() = 9;
  assert(*(mut squares.try_get_or_insert(3, 0)).or_panic() == 9);  // already there
  assert(squares.try_clone().or_panic() == squares);
}

// example: get_or_insert
void get_or_insert() safe {
  flat_map<char, int> counts;
  for (char c : [char; 4]{'d', 'a', 'd', 'a'})
    *mut counts.get_or_insert(c, 0) += 1;
  assert(counts['d'] == 2 && counts['a'] == 2);
}

// example: remove
void remove() safe {
  flat_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  assert(mut ages.remove("Ada") == optional<int>(.some(36)));
  assert((mut ages.remove("Ada")).is_none());
}

// example: clear
void clear() safe {
  flat_map<int, int> m;
  mut m.insert(1, 10);
  mut m.clear();
  assert(m.empty());
}

// example: retain
void retain() safe {
  flat_map<int, int> m;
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
  flat_map<int, string> names;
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
  flat_map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  int digits = 0;
  for (const int^ k : names.keys())
    digits = digits * 10 + *k;
  assert(digits == 12);
}

// example: values
void values() safe {
  flat_map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  mut ages.insert(string("Grace"), 85);
  int sum = 0;
  for (const int^ age : ages.values())
    sum += *age;
  assert(sum == 121);
}

// example: for_each
void for_each_entry() safe {
  flat_map<int, int> m;
  mut m.insert(1, 10);
  mut m.insert(2, 20);
  mut m.for_each([](const int^ key, int^ value) safe { *value += *key; });
  assert(format("{}", m) == "{1: 11, 2: 22}");
}

// example: into_iter
void into_iter() safe {
  flat_map<int, string> names;
  mut names.insert(2, string("two"));
  mut names.insert(1, string("one"));
  vector<string> values;
  for (map_entry<int, string> e : (rel names).into_iter())
    mut values.push_back(rel e.value);
  assert(values[0] == "one" && values[1] == "two");
}

// end

int main() {
  try_insert(); try_get_or_insert();
  construct(); ordered_map(); size(); empty(); contains_key(); get_value(); get_mut();
  subscript(); first(); last(); entries(); lower_bound(); upper_bound(); key_comp();
  equal_maps(); insert(); get_or_insert(); remove(); clear(); retain(); iter();
  keys(); values(); for_each_entry(); into_iter();
}
