// The examples of spec/std2-guide/deque.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: deque
void construct() safe {
  deque<int> d;
  assert(d.empty());
  mut d.push_back(1);
  mut d.push_back(2);
  deque<int> copy = cpy d;
  mut copy.push_front(0);
  assert(d.size() == 2 && copy.size() == 3);

  deque<int> list = {1, 2, 3};
  deque<int> counted = to<deque<int>>(views::iota(1, 4));
  assert(format("{}", counted) == "[1, 2, 3]");
  assert(list == counted);
}

// example: size
void size() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  assert(d.size() == 3);
}

// example: capacity
void capacity() safe {
  deque<int> d;
  assert(d.capacity() == 0);
  mut d.reserve(8);
  mut d.push_back(1);
  assert(d.capacity() == 8);
}

// example: empty
void empty() safe {
  deque<int> d;
  assert(d.empty());
  mut d.push_back(1);
  assert(!d.empty());
}

// example: operator[]
void subscript() safe {
  deque<int> d;
  mut d.push_back(10);
  mut d.push_back(20);
  mut d.push_front(5);
  assert(d[0] == 5 && d[2] == 20);
  mut d[2] = 25;
  assert(d[2] == 25);
}

// example: get
void get_element() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  assert(*d.get(1).or_panic() == 2);
  assert(d.get(3).is_none());
}

// example: get_mut
void get_mut() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  *(mut d.get_mut(1)).or_panic() = 20;
  assert(d[1] == 20);
  assert((mut d.get_mut(3)).is_none());
}

// example: first
void first_last() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  assert(*d.first().or_panic() == 1);
  assert(*d.last().or_panic() == 3);
  deque<int> none;
  assert(none.first().is_none() && none.last().is_none());
}

// example: first_mut
void first_last_mut() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  *(mut d.first_mut()).or_panic() = 10;
  *(mut d.last_mut()).or_panic() = 30;
  assert(d[0] == 10 && d[2] == 30);
  deque<int> none;
  assert((mut none.first_mut()).is_none());
}

// example: front
void front() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  assert(*d.front() == 1);
  *mut d.front() = 10;
  assert(d[0] == 10);
}

// example: back
void back() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  assert(*d.back() == 3);
  *mut d.back() = 30;
  assert(d[2] == 30);
}

// example: operator==
void equal_deques() safe {
  deque<int> a = to<deque<int>>(views::iota(1, 4));
  deque<int> b = cpy a;
  assert(a == b);
  mut b.push_back(4);
  assert(a != b);
}

// example: push_back
void push_back() safe {
  deque<string> names;
  mut names.push_back(string("Ada"));
  mut names.push_back(string("Grace"));
  assert(*names.back() == "Grace");
}

// example: push_front
void push_front() safe {
  deque<int> d;
  mut d.push_front(2);
  mut d.push_front(1);
  assert(format("{}", d) == "[1, 2]");
}

// example: insert
void insert() safe {
  deque<int> d;
  mut d.push_back(1);
  mut d.push_back(3);
  mut d.insert(1, 2);
  assert(format("{}", d) == "[1, 2, 3]");
}

// example: resize
void resize() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  mut d.resize(5, 9);
  assert(format("{}", d) == "[1, 2, 3, 9, 9]");
  mut d.resize(1, 0);
  assert(d.size() == 1);
}

// example: reserve
void reserve() safe {
  deque<int> d;
  mut d.reserve(50);
  assert(d.capacity() >= 50 && d.empty());
}

// example: try_reserve
void try_reserve() safe {
  deque<int> d;
  assert(!mut d.try_reserve(std::size_t(-1)));  // no such memory
  assert(mut d.try_reserve(50));
  assert(d.capacity() >= 50 && d.empty());
}

// example: try_push_back
void try_push_back() safe {
  deque<int> d;
  assert((mut d.try_push_back(2)).is_ok());
  assert((mut d.try_push_front(1)).is_ok());
  assert(format("{}", d) == "[1, 2]");
}

// example: try_resize
void try_resize() safe {
  deque<int> d;
  if (mut d.try_resize(3, 7)) assert(format("{}", d) == "[7, 7, 7]");
  match (d.try_clone()) {
    .some(copy) => assert(copy == d);
    .none       => assert(d.size() == 3);  // no memory: d is untouched
  };
  if (mut d.try_shrink_to_fit()) assert(d.capacity() == d.size());
}

// example: pop_front
void pop_front() safe {
  deque<int> d;
  mut d.push_back(1);
  mut d.push_back(2);
  assert(mut d.pop_front() == optional<int>(.some(1)));
  assert(mut d.pop_front() == optional<int>(.some(2)));
  assert((mut d.pop_front()).is_none());
}

// example: pop_back
void pop_back() safe {
  deque<int> d;
  mut d.push_back(1);
  mut d.push_back(2);
  assert(mut d.pop_back() == optional<int>(.some(2)));
  assert(d.size() == 1);
}

// example: remove
void remove() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 5));
  int removed = mut d.remove(1);
  assert(removed == 2);
  assert(format("{}", d) == "[1, 3, 4]");
}

// example: truncate
void truncate() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  mut d.truncate(1);
  assert(d.size() == 1);
  mut d.truncate(5);  // longer than the deque: no effect
  assert(d.size() == 1);
}

// example: clear
void clear() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  mut d.clear();
  assert(d.empty() && d.capacity() >= 3);
}

// example: retain
void retain() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 5));
  mut d.retain([](const int^ x) safe { return *x % 2 == 0; });
  assert(format("{}", d) == "[2, 4]");
}

// example: retain_mut
void retain_mut() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 5));
  mut d.retain_mut([](int^ x) safe { *x *= 10; return *x > 20; });
  assert(format("{}", d) == "[30, 40]");
}

// example: shrink_to_fit
void shrink_to_fit() safe {
  deque<int> d;
  mut d.reserve(100);
  mut d.push_back(1);
  mut d.shrink_to_fit();
  assert(d.capacity() == 1);
}

// example: swap
void swap_elements() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  mut d.swap(0, 2);
  assert(format("{}", d) == "[3, 2, 1]");
}

// example: try_insert
void try_insert() safe {
  deque<int> d;
  mut d.push_back(1);
  mut d.push_back(3);
  assert((mut d.try_insert(1, 2)).is_ok());
  assert((mut d.try_insert(9, 7)).err_or_panic() == 7);  // 7 comes back
  assert(format("{}", d) == "[1, 2, 3]");
}

// example: try_remove
void try_remove() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 5));
  assert((mut d.try_remove(1)).or_panic() == 2);
  assert((mut d.try_remove(3)).is_none());
  assert(format("{}", d) == "[1, 3, 4]");
}

// example: try_swap
void try_swap() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  assert(!mut d.try_swap(0, 3));
  assert(mut d.try_swap(0, 2));
  assert(format("{}", d) == "[3, 2, 1]");
}

// example: iter
void iter() safe {
  deque<int> d = to<deque<int>>(views::iota(1, 4));
  int sum = 0;
  for (const int^ x : d.iter())
    sum += *x;
  assert(sum == 6);
  for (int^ x : mut d)
    *x *= 10;
  for (int^ x : mut d.iter())
    *x += 1;
  assert(d == deque<int>{11, 21, 31});
}

// example: into_iter
void into_iter() safe {
  deque<string> names;
  mut names.push_back(string("Ada"));
  mut names.push_back(string("Grace"));
  string all;
  for (string name : (rel names).into_iter())
    mut all.append(name.str());
  assert(all == "AdaGrace");
}
// end

int main() {
  construct(); size(); capacity(); empty(); subscript(); get_element(); get_mut();
  first_last(); first_last_mut(); try_insert(); try_remove(); try_swap(); front();
  try_reserve(); try_push_back(); try_resize();
  back(); equal_deques(); push_back(); push_front(); insert(); resize(); reserve();
  pop_front(); pop_back(); remove(); truncate(); clear(); retain(); retain_mut();
  shrink_to_fit(); swap_elements(); iter(); into_iter();
}
