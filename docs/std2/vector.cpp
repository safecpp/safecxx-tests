// The examples of spec/std2-guide/vector.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: vector
void construct() safe {
  vector<int> empty;
  vector<int> v = {1, 2, 3};
  vector<int> copy = cpy v;
  mut copy.push_back(4);
  assert(empty.empty());
  assert(v.size() == 3 && copy.size() == 4);
}

// example: with_capacity
void with_capacity() safe {
  auto v = vector<int>::with_capacity(100);
  assert(v.empty() && v.capacity() == 100);
}

// example: size
void size() safe {
  vector<int> v = {1, 2, 3};
  assert(v.size() == 3);
}

// example: capacity
void capacity() safe {
  auto v = vector<int>::with_capacity(8);
  mut v.push_back(1);
  assert(v.capacity() == 8);
}

// example: empty
void empty() safe {
  vector<int> v;
  assert(v.empty());
  mut v.push_back(1);
  assert(!v.empty());
}

// example: operator[]
void subscript() safe {
  vector<int> v = {10, 20, 30};
  assert(v[1] == 20);
  mut v[1] = 25;
  assert(v[1] == 25);
}

// example: operator[] unchecked
void unchecked_subscript() safe {
  vector<int> v = {10, 20, 30};
  int sum = 0;
  for (std::size_t i = 0; i < v.size(); ++i)
    sum += v[i; unsafe];  // i is in bounds
  assert(sum == 60);
}

// example: front
void front() safe {
  vector<int> v = {10, 20, 30};
  assert(*v.front() == 10);
  *mut v.front() = 11;
  assert(v[0] == 11);
}

// example: back
void back() safe {
  vector<int> v = {10, 20, 30};
  assert(*v.back() == 30);
}

// example: get
void get_element() safe {
  vector<int> v = {10, 20, 30};
  assert(*v.get(1).or_panic() == 20);
  assert(v.get(3).is_none());
  int found = match (v.get(7)) {
    .some(x) => *x;
    .none    => -1;
  };
  assert(found == -1);
}

// example: get_mut
void get_mut() safe {
  vector<int> v = {10, 20, 30};
  *(mut v.get_mut(1)).or_panic() += 1;
  assert(v[1] == 21);
  assert((mut v.get_mut(3)).is_none());
}

// example: first
void first_last() safe {
  vector<int> v = {10, 20, 30};
  assert(*v.first().or_panic() == 10);
  assert(*v.last().or_panic() == 30);
  vector<int> none;
  assert(none.first().is_none() && none.last().is_none());
}

// example: first_mut
void first_last_mut() safe {
  vector<int> v = {10, 20, 30};
  *(mut v.first_mut()).or_panic() = 1;
  *(mut v.last_mut()).or_panic() = 3;
  assert((v == vector<int>{1, 20, 3}));
  vector<int> none;
  assert((mut none.last_mut()).is_none());
}

// example: slice
void slice() safe {
  vector<int> v = {3, 1, 2};
  sort(mut v.slice());
  assert(v[0] == 1 && v[2] == 3);
}

// example: data
void data() safe {
  vector<int> v = {1, 2, 3};
  const int* p = v.data();
  unsafe { assert(p[2] == 3); }
}

// example: contains
void contains() safe {
  vector<int> v = {1, 2, 3};
  assert(v.contains(2));
  assert(!v.contains(7));
}

// example: operator==
void equal_vectors() safe {
  vector<int> a = {1, 2};
  vector<int> b = {1, 2};
  assert(a == b);
}

// example: operator<
void less_than() safe {
  vector<int> a = {1, 2};
  vector<int> b = {1, 2, 0};
  vector<int> c = {1, 3};
  assert(a < b && b < c);
  assert(c > a && a <= a && b >= a);
}

// example: push_back
void push_back() safe {
  vector<string> names;
  mut names.push_back(string("Ada"));
  mut names.push_back(string("Grace"));
  assert(names.size() == 2);
}

// example: insert
void insert() safe {
  vector<int> v = {1, 3};
  mut v.insert(1, 2);
  assert((v == vector<int>{1, 2, 3}));
}

// example: try_insert
void try_insert() safe {
  vector<string> v = {string("a"), string("c")};
  assert((mut v.try_insert(1, string("b"))).is_ok());
  assert(v.size() == 3 && v[1] == "b");
  // Position 9 doesn't exist: the string comes back.
  string back = (mut v.try_insert(9, string("z"))).err_or_panic();
  assert(back == "z" && v.size() == 3);
}

// example: try_insert_range
void try_insert_range() safe {
  vector<int> v = {1, 4};
  vector<int> middle = {2, 3};
  assert(!mut v.try_insert_range(3, middle.slice()));  // past the end
  assert(mut v.try_insert_range(1, middle.slice()));
  assert(mut v.try_append_range(middle.slice()));
  assert(mut v.try_resize(7, 0));
  assert((v == vector<int>{1, 2, 3, 4, 2, 3, 0}));
}

// example: try_clone
void try_clone() safe {
  vector<int> v = {1, 2, 3};
  match (v.try_clone()) {
    .some(copy) => assert(copy == v);
    .none       => assert(v.size() == 3);  // no memory: v is untouched
  };
}

// example: try_append
void try_append() safe {
  vector<int> v = vector<int>::try_with_capacity(8).or_panic();
  assert(v.capacity() >= 8 && v.empty());
  vector<int> more = {1, 2};
  match (mut v.try_append(rel more)) {
    .ok(_)     => assert(v.size() == 2);
    .err(back) => assert(back.size() == 2 && v.empty());  // no memory
  };
  match (mut v.try_extend(views::iota(3, 6))) {
    .ok(_)     => assert((v == vector<int>{1, 2, 3, 4, 5}));
    .err(item) => assert(item >= 3);  // the item there was no room for
  };
  if (mut v.try_shrink_to_fit()) assert(v.capacity() == v.size());
}

// example: try_remove
void try_remove() safe {
  vector<int> v = {1, 2, 3, 4};
  assert((mut v.try_remove(0)).or_panic() == 1);
  assert((mut v.try_swap_remove(0)).or_panic() == 2);
  assert((v == vector<int>{4, 3}));
  assert((mut v.try_remove(2)).is_none());
  assert((mut v.try_swap_remove(2)).is_none());
  assert(v.size() == 2);
}

// example: try_erase
void try_erase() safe {
  vector<int> v = {1, 2, 3, 4};
  assert(!mut v.try_erase(3, 5));  // past the end
  assert(!mut v.try_erase(3, 1));  // reversed
  assert(v.size() == 4);
  assert(mut v.try_erase(1, 3));
  assert((v == vector<int>{1, 4}));
}

// example: try_split_off
void try_split_off() safe {
  vector<int> v = {1, 2, 3, 4};
  assert((mut v.try_split_off(5)).is_none());
  vector<int> tail = (mut v.try_split_off(1)).or_panic();
  assert(v.size() == 1);
  assert((tail == vector<int>{2, 3, 4}));
}

// example: try_swap
void try_swap() safe {
  vector<int> v = {1, 2, 3};
  assert(!mut v.try_swap(0, 3));
  assert((v == vector<int>{1, 2, 3}));
  assert(mut v.try_swap(0, 2));
  assert((v == vector<int>{3, 2, 1}));
}

// example: append
void append() safe {
  vector<int> v = {1, 2};
  vector<int> more = {3, 4};
  mut v.append(rel more);  // 'more' can't be used after this
  assert((v == vector<int>{1, 2, 3, 4}));
}

// example: append_range
void append_range() safe {
  vector<int> v = {1, 2};
  vector<int> more = {3, 4};
  mut v.append_range(more.slice());
  assert(v.size() == 4 && more.size() == 2);
}

// example: insert_range
void insert_range() safe {
  vector<int> v = {1, 4};
  vector<int> middle = {2, 3};
  mut v.insert_range(1, middle.slice());
  assert((v == vector<int>{1, 2, 3, 4}));
}

// example: extend
void extend() safe {
  vector<int> v = {1, 2};
  mut v.extend(views::iota(3, 6));
  assert((v == vector<int>{1, 2, 3, 4, 5}));
}

// example: resize
void resize() safe {
  vector<int> v = {1, 2, 3};
  mut v.resize(5, 9);
  assert((v == vector<int>{1, 2, 3, 9, 9}));
  mut v.resize(1, 0);
  assert(v.size() == 1);
}

// example: reserve
void reserve() safe {
  vector<int> v;
  mut v.reserve(50);
  assert(v.capacity() >= 50 && v.empty());
}

// example: try_reserve
void try_reserve() safe {
  vector<int> v;
  assert(!mut v.try_reserve(std::size_t(-1)));  // no such memory
  assert(v.capacity() == 0);
  if (mut v.try_reserve(50)) {
    for (int i = 0; i < 50; ++i)
      mut v.push_back(i);  // allocates nothing
    assert(v.size() == 50);
  }
}

// example: try_push_back
void try_push_back() safe {
  vector<string> v;
  match (mut v.try_push_back(string("a"))) {
    .ok(_)  => assert(v.size() == 1);
    .err(s) => assert(s == "a" && v.empty());  // no memory: the string is back
  };
}

// example: pop_back
void pop_back() safe {
  vector<int> v = {1, 2};
  assert(mut v.pop_back() == optional<int>(.some(2)));
  mut v.clear();
  assert((mut v.pop_back()).is_none());
}

// example: remove
void remove() safe {
  vector<int> v = {1, 2, 3};
  int removed = mut v.remove(0);
  assert(removed == 1);
  assert((v == vector<int>{2, 3}));
}

// example: swap_remove
void swap_remove() safe {
  vector<int> v = {1, 2, 3, 4};
  int removed = mut v.swap_remove(0);
  assert(removed == 1);
  assert((v == vector<int>{4, 2, 3}));
}

// example: erase
void erase() safe {
  vector<int> v = {1, 2, 3, 4};
  mut v.erase(1, 3);
  assert((v == vector<int>{1, 4}));
}

// example: split_off
void split_off() safe {
  vector<int> v = {1, 2, 3, 4};
  vector<int> tail = mut v.split_off(1);
  assert(v.size() == 1);
  assert((tail == vector<int>{2, 3, 4}));
}

// example: truncate
void truncate() safe {
  vector<int> v = {1, 2, 3};
  mut v.truncate(1);
  assert(v.size() == 1);
  mut v.truncate(5);  // longer than the vector: no effect
  assert(v.size() == 1);
}

// example: clear
void clear() safe {
  vector<int> v = {1, 2, 3};
  mut v.clear();
  assert(v.empty() && v.capacity() >= 3);
}

// example: retain
void retain() safe {
  vector<int> v = {1, 2, 3, 4};
  mut v.retain([](const int^ x) safe { return *x % 2 == 0; });
  assert((v == vector<int>{2, 4}));
}

// example: retain_mut
void retain_mut() safe {
  vector<int> v = {1, 2, 3, 4};
  mut v.retain_mut([](int^ x) safe { *x *= 10; return *x > 20; });
  assert((v == vector<int>{30, 40}));
}

// example: dedup
void dedup() safe {
  vector<int> v = {1, 1, 2, 2, 1};
  mut v.dedup();
  assert((v == vector<int>{1, 2, 1}));
}

// example: shrink_to_fit
void shrink_to_fit() safe {
  auto v = vector<int>::with_capacity(100);
  mut v.push_back(1);
  mut v.shrink_to_fit();
  assert(v.capacity() == 1);
}

// example: swap
void swap_elements() safe {
  vector<int> v = {1, 2, 3};
  mut v.swap(0, 2);
  assert((v == vector<int>{3, 2, 1}));
}

// example: iter
void iter() safe {
  vector<int> v = {1, 2, 3};
  int sum = 0;
  for (const int^ x : v.iter())
    sum += *x;
  assert(sum == 6);
  for (int^ x : mut v.iter())
    *x *= 10;
  assert(v[2] == 30);
}

// example: into_iter
void into_iter() safe {
  vector<string> names = {string("Ada"), string("Grace")};
  string all;
  for (string name : (rel names).into_iter())
    mut all.append(name.str());
  assert(all == "AdaGrace");
}
// end

int main() {
  construct(); with_capacity(); size(); capacity(); empty(); subscript();
  unchecked_subscript(); front(); back(); get_element(); get_mut();
  first_last(); first_last_mut(); try_insert(); try_remove(); try_erase();
  try_split_off(); try_swap(); try_reserve(); try_push_back(); slice();
  try_insert_range(); try_clone(); try_append(); data(); contains();
  equal_vectors(); less_than(); push_back(); insert(); append(); append_range();
  insert_range(); extend(); resize(); reserve(); pop_back(); remove();
  swap_remove(); erase(); split_off(); truncate(); clear(); retain(); retain_mut();
  dedup(); shrink_to_fit(); swap_elements(); iter(); into_iter();
}
