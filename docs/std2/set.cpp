// The examples of spec/std2-guide/set.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: set
void construct() safe {
  set<string> names;
  mut names.insert(string("Grace"));
  mut names.insert(string("Ada"));
  set<string> copy = cpy names;
  mut copy.clear();
  assert(copy.empty());
  assert(format("{}", names) == "{\"Ada\", \"Grace\"}");

  set<int> squares = {9, 1, 4};
  assert(format("{}", squares) == "{1, 4, 9}");
}

// example: set order setup
struct by_last_digits {
  int base;  // 10 for the last digit, 100 for the last two

  bool operator()(const self^, const int^ a, const int^ b) safe {
    return *a % self->base < *b % self->base;
  }
};

// example: set order
void ordered_set() safe {
  set<int, by_last_digits> s(by_last_digits{10});
  assert(mut s.insert(19));
  assert(mut s.insert(21));
  assert(!mut s.insert(39));  // the same key as 19 in this order
  assert(format("{}", s) == "{21, 19}");
}

// example: flat_set
void construct_flat() safe {
  flat_set<int> s = {2, 1};
  flat_set<int> copy = cpy s;
  mut copy.insert(3);
  assert(format("{}", s) == "{1, 2}" && copy.size() == 3);

  flat_set<int, by_last_digits> digits(by_last_digits{10});
  mut digits.insert(19);
  mut digits.insert(21);
  assert(format("{}", digits) == "{21, 19}");
}

// example: size
void size() safe {
  set<int> s;
  mut s.insert(5);
  mut s.insert(5);
  assert(s.size() == 1);
}

// example: empty
void empty() safe {
  set<int> s;
  assert(s.empty());
  mut s.insert(5);
  assert(!s.empty());
}

// example: contains
void contains() safe {
  set<string> names;
  mut names.insert(string("Ada"));
  assert(names.contains("Ada"));
  assert(!names.contains("Grace"));
}

// example: first
void first() safe {
  set<int> s;
  assert(s.first().is_none());
  mut s.insert(5);
  mut s.insert(3);
  assert(*s.first().or_panic() == 3);
}

// example: last
void last() safe {
  set<int> s;
  mut s.insert(5);
  mut s.insert(3);
  assert(*s.last().or_panic() == 5);
}

// example: key_comp
void key_comp() safe {
  set<int> s;
  const less<int>^ before = s.key_comp();
  assert((*before)(1, 2));
}

// example: set::lower_bound
void set_lower_bound() safe {
  set<int> s = to<set<int>>(vector<int>{10, 20, 30, 40}.into_iter());
  int sum = 0;
  for (const int^ k : s.lower_bound(30))
    sum += *k;
  assert(sum == 30 + 40);
}

// example: set::upper_bound
void set_upper_bound() safe {
  set<int> s = to<set<int>>(vector<int>{10, 20, 30, 40}.into_iter());
  int sum = 0;
  for (const int^ k : s.upper_bound(30))
    sum += *k;
  assert(sum == 40);
}

// example: set::range
void set_range() safe {
  set<int> s = to<set<int>>(vector<int>{10, 20, 30, 40}.into_iter());
  int sum = 0;
  for (const int^ k : s.range(20, 40))
    sum += *k;
  assert(sum == 20 + 30);
}

// example: flat_set::slice
void flat_set_slice() safe {
  flat_set<int> s = to<flat_set<int>>(vector<int>{30, 10, 20}.into_iter());
  const [int; dyn]^ keys = s.slice();
  assert((*keys)~length == 3);
  assert(keys[0] == 10 && keys[2] == 30);
}

// example: flat_set::lower_bound
void flat_set_lower_bound() safe {
  flat_set<int> s = to<flat_set<int>>(vector<int>{10, 20, 30}.into_iter());
  assert(s.lower_bound(20) == 1);  // the position of 20
  assert(s.lower_bound(15) == 1);  // the next larger key is 20
  assert(s.lower_bound(99) == s.size());
}

// example: flat_set::upper_bound
void flat_set_upper_bound() safe {
  flat_set<int> s = to<flat_set<int>>(vector<int>{10, 20, 30, 40}.into_iter());
  // How many keys there are from 20 to 30.
  assert(s.upper_bound(30) - s.lower_bound(20) == 2);
}

// example: insert
void insert() safe {
  set<string> names;
  assert(mut names.insert(string("Ada")));
  assert(!mut names.insert(string("Ada")));
  assert(names.size() == 1);
}

// example: try_insert
void try_insert() safe {
  set<string> names;
  match (mut names.try_insert(string("Ada"))) {
    .ok(added) => assert(added && names.size() == 1);
    .err(name) => assert(name == "Ada" && names.empty());  // no memory
  };
  flat_set<int> ids;
  assert((mut ids.try_insert(7)).or_panic());
  assert(!(mut ids.try_insert(7)).or_panic());  // already there
}

// example: try_clone
void try_clone() safe {
  set<int> ids = {3, 1, 2};
  match (ids.try_clone()) {
    .some(copy) => assert(copy.size() == 3 && copy.contains(2));
    .none       => assert(ids.size() == 3);  // no memory: ids is untouched
  };
  flat_set<int> flat = {3, 1, 2};
  assert(flat.try_clone().or_panic().size() == 3);
}

// example: remove
void remove() safe {
  set<string> names;
  mut names.insert(string("Ada"));
  assert(mut names.remove("Ada"));
  assert(!mut names.remove("Ada"));
}

// example: set::pop_first
void set_pop_first() safe {
  set<int> s;
  mut s.insert(5);
  mut s.insert(3);
  assert(mut s.pop_first() == optional<int>(.some(3)));
  assert(s.size() == 1);
}

// example: set::pop_last
void set_pop_last() safe {
  set<int> s;
  mut s.insert(5);
  mut s.insert(3);
  assert(mut s.pop_last() == optional<int>(.some(5)));
  assert(s.size() == 1);
}

// example: clear
void clear() safe {
  set<int> s;
  mut s.insert(5);
  mut s.clear();
  assert(s.empty());
}

// example: retain
void retain() safe {
  set<int> s = to<set<int>>(views::iota(1, 7));
  mut s.retain([](const int^ k) safe { return *k % 2 == 0; });
  assert(format("{}", s) == "{2, 4, 6}");
}

// example: operator==
void equal_sets() safe {
  set<int> a = to<set<int>>(vector<int>{1, 2}.into_iter());
  set<int> b = to<set<int>>(vector<int>{2, 1}.into_iter());
  assert(a == b);
  mut b.insert(3);
  assert(a != b);
}

// example: ordered::cmp
void compare_sets() safe {
  set<int> a = to<set<int>>(vector<int>{1, 2}.into_iter());
  set<int> b = to<set<int>>(vector<int>{1, 3}.into_iter());
  assert(a.ordered::cmp(b) == ordering::less);
  assert(a.ordered::lt(b));
}

// example: is_subset
void is_subset() safe {
  set<int> small = to<set<int>>(views::iota(1, 3));
  set<int> large = to<set<int>>(views::iota(1, 6));
  assert(small.is_subset(large));
  assert(!large.is_subset(small));
}

// example: is_superset
void is_superset() safe {
  set<int> small = to<set<int>>(views::iota(1, 3));
  set<int> large = to<set<int>>(views::iota(1, 6));
  assert(large.is_superset(small));
}

// example: is_disjoint
void is_disjoint() safe {
  set<int> low = to<set<int>>(views::iota(1, 4));
  set<int> high = to<set<int>>(views::iota(4, 7));
  assert(low.is_disjoint(high));
  mut high.insert(3);
  assert(!low.is_disjoint(high));
}

// example: set_union
void union_of_sets() safe {
  set<int> a = to<set<int>>(views::iota(1, 4));
  set<int> b = to<set<int>>(views::iota(3, 6));
  assert(format("{}", set_union(a, b)) == "{1, 2, 3, 4, 5}");
}

// example: set_intersection
void intersection_of_sets() safe {
  set<int> a = to<set<int>>(views::iota(1, 4));
  set<int> b = to<set<int>>(views::iota(3, 6));
  assert(format("{}", set_intersection(a, b)) == "{3}");
}

// example: set_difference
void difference_of_sets() safe {
  set<int> a = to<set<int>>(views::iota(1, 4));
  set<int> b = to<set<int>>(views::iota(3, 6));
  assert(format("{}", set_difference(a, b)) == "{1, 2}");
}

// example: set_symmetric_difference
void symmetric_difference_of_sets() safe {
  set<int> a = to<set<int>>(views::iota(1, 4));
  set<int> b = to<set<int>>(views::iota(3, 6));
  assert(format("{}", set_symmetric_difference(a, b)) == "{1, 2, 4, 5}");
}

// example: iter
void iter() safe {
  set<int> s = to<set<int>>(vector<int>{3, 1, 2}.into_iter());
  int digits = 0;
  for (const int^ k : s.iter())
    digits = digits * 10 + *k;
  assert(digits == 123);

  int backwards = 0;
  for (const int^ k : views::reverse(s.iter()))
    backwards = backwards * 10 + *k;
  assert(backwards == 321);
}

// example: into_iter
void into_iter() safe {
  set<string> names;
  mut names.insert(string("Grace"));
  mut names.insert(string("Ada"));
  vector<string> sorted;
  for (string name : (rel names).into_iter())
    mut sorted.push_back(rel name);
  assert(sorted[0] == "Ada" && sorted[1] == "Grace");
}
// end

int main() {
  try_insert(); try_clone();
  construct(); ordered_set(); construct_flat(); size(); empty(); contains(); first();
  last(); key_comp(); set_lower_bound(); set_upper_bound(); set_range();
  flat_set_slice(); flat_set_lower_bound(); flat_set_upper_bound(); insert();
  remove(); set_pop_first(); set_pop_last(); clear(); retain(); equal_sets();
  compare_sets(); is_subset(); is_superset(); is_disjoint(); union_of_sets();
  intersection_of_sets(); difference_of_sets(); symmetric_difference_of_sets();
  iter(); into_iter();
}
