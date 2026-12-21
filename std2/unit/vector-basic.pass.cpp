// std2::vector, construction and access: the default and initializer-list
// constructors, with_capacity, the copy constructor, push_back and growth,
// pop_back, clear, size / capacity / empty, reserve, shrink_to_fit, data,
// operator[], front, back, slice, == and <.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

void default_constructed() safe {
  std2::vector<int> v { };
  CHECK_EQ(v.size(), 0u);
  CHECK_EQ(v.capacity(), 0u);
  CHECK(v.empty());
  CHECK(v.data() == nullptr);
  CHECK_EQ((*v.slice())~length, 0u);
  // Operations that do nothing on an empty vector.
  mut v.clear();
  mut v.truncate(0);
  mut v.shrink_to_fit();
  mut v.reserve(0);
  CHECK(mut v.pop_back().is_none());
  CHECK_EQ(v.capacity(), 0u);
}

void initializer_list_constructed() safe {
  std2::vector<int> v { 1, 2, 3 };
  CHECK_EQ(v.size(), 3u);
  CHECK(v.capacity() >= 3u);
  CHECK_EQ(v[0], 1);
  CHECK_EQ(v[1], 2);
  CHECK_EQ(v[2], 3);
  {
    std2::vector<unit::counted> c { unit::counted(1), unit::counted(2) };
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(c[1].value, 2);
  }
  CHECK_EQ(unit::live(), 0);
}

void with_capacity() safe {
  auto v = std2::vector<int>::with_capacity(10);
  CHECK(v.empty());
  CHECK(v.capacity() >= 10u);
  const int* before = v.data();
  for (int i = 0; i < 10; ++i) mut v.push_back(i);
  // No reallocation within the capacity asked for.
  CHECK(v.data() == before);
  auto none = std2::vector<int>::with_capacity(0);
  CHECK_EQ(none.capacity(), 0u);
}

// The capacity doubles, so many pushes cause few reallocations, and every
// element survives each move to a new buffer.
void push_back_and_growth() safe {
  std2::vector<int> v { };
  std::size_t reallocations = 0;
  std::size_t capacity = 0;
  for (int i = 0; i < 1000; ++i) {
    mut v.push_back(i);
    CHECK(v.capacity() >= v.size());
    if (v.capacity() != capacity) {
      ++reallocations;
      capacity = v.capacity();
    }
  }
  CHECK_EQ(v.size(), 1000u);
  CHECK(reallocations <= 11u);
  for (int i = 0; i < 1000; ++i) CHECK_EQ(v[(std::size_t)i], i);
}

void push_back_owning_elements() safe {
  {
    std2::vector<std2::string> names { };
    for (int i = 0; i < 100; ++i) mut names.push_back(std2::to_string(i));
    CHECK(names[0] == std2::string_view("0"));
    CHECK(names[99] == std2::string_view("99"));

    std2::vector<unit::counted> c { };
    for (int i = 0; i < 100; ++i) mut c.push_back(unit::counted(i));
    CHECK_EQ(unit::live(), 100);
    // Growth relocates; it never copies.
    CHECK_EQ(unit::copies(), 0);
  }
  CHECK_EQ(unit::live(), 0);
}

void pop_back() safe {
  {
    std2::vector<unit::counted> v { };
    mut v.push_back(unit::counted(1));
    mut v.push_back(unit::counted(2));
    {
      unit::counted last = mut v.pop_back().or_panic();
      CHECK_EQ(last.value, 2);
      CHECK_EQ(v.size(), 1u);
      CHECK_EQ(unit::live(), 2);
    }
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(mut v.pop_back().or_panic().value, 1);
    CHECK(mut v.pop_back().is_none());
    CHECK(v.empty());
    // The capacity is kept.
    CHECK(v.capacity() >= 2u);
  }
  CHECK_EQ(unit::live(), 0);
}

void clear() safe {
  std2::vector<unit::counted> v { };
  for (int i = 0; i < 5; ++i) mut v.push_back(unit::counted(i));
  std::size_t capacity = v.capacity();
  mut v.clear();
  CHECK_EQ(unit::live(), 0);
  CHECK(v.empty());
  CHECK_EQ(v.capacity(), capacity);
  // Usable again afterwards.
  mut v.push_back(unit::counted(9));
  CHECK_EQ(v[0].value, 9);
  mut v.clear();
  mut v.clear();
  CHECK_EQ(unit::live(), 0);
}

void reserve() safe {
  std2::vector<std2::string> v { };
  mut v.push_back(std2::string("kept"));
  mut v.reserve(50);
  CHECK(v.capacity() >= 50u);
  CHECK_EQ(v.size(), 1u);
  CHECK(v[0] == std2::string_view("kept"));
  // Asking for less than there is changes nothing.
  std::size_t capacity = v.capacity();
  const std2::string* data = v.data();
  mut v.reserve(10);
  mut v.reserve(capacity);
  CHECK_EQ(v.capacity(), capacity);
  CHECK(v.data() == data);
}

void shrink_to_fit() safe {
  {
    std2::vector<unit::counted> v { };
    mut v.reserve(64);
    for (int i = 0; i < 3; ++i) mut v.push_back(unit::counted(i));
    mut v.shrink_to_fit();
    CHECK_EQ(v.capacity(), 3u);
    CHECK_EQ(v.size(), 3u);
    CHECK_EQ(v[2].value, 2);
    CHECK_EQ(unit::live(), 3);
    // Already exact: nothing happens.
    const unit::counted* data = v.data();
    mut v.shrink_to_fit();
    CHECK(v.data() == data);
    // Empty with capacity: the buffer goes.
    mut v.clear();
    mut v.shrink_to_fit();
    CHECK_EQ(v.capacity(), 0u);
    CHECK(v.data() == nullptr);
    mut v.push_back(unit::counted(7));
    CHECK_EQ(v[0].value, 7);
  }
  CHECK_EQ(unit::live(), 0);
}

int sum(const std2::vector<int>^ v) safe {
  int total = 0;
  for (std::size_t i = 0; i < v.size(); ++i) total += v[i];
  return total;
}

void subscript() safe {
  std2::vector<int> v { 10, 20, 30 };
  // Through a shared borrow, and through a mutable one.
  CHECK_EQ(sum(v), 60);
  mut v[0] = 11;
  mut v[2] += 5;
  CHECK_EQ(v[0], 11);
  CHECK_EQ(v[v.size() - 1], 35);
  int^ middle = mut v[1];
  *middle = 21;
  CHECK_EQ(sum(v), 67);
  // The form that skips the bounds check, for unsafe code that has already
  // established the index.
  unsafe {
    int unchecked = v[1; unsafe];
    CHECK_EQ(unchecked, 21);
    mut v[1; unsafe] = 22;
  }
  CHECK_EQ(v[1], 22);
}

int first_of(const std2::vector<int>^ v) safe { return *v.front(); }
int last_of(const std2::vector<int>^ v) safe { return *v.back(); }

void front_and_back() safe {
  std2::vector<int> v { 1, 2, 3 };
  CHECK_EQ(first_of(v), 1);
  CHECK_EQ(last_of(v), 3);
  *mut v.front() = 10;
  *mut v.back() = 30;
  CHECK_EQ(v[0], 10);
  CHECK_EQ(v[2], 30);
  // One element: front and back are the same element.
  std2::vector<int> one { 5 };
  CHECK_EQ(first_of(one), 5);
  CHECK_EQ(last_of(one), 5);
  *mut one.front() = 6;
  CHECK_EQ(*one.back(), 6);
}

std::size_t length_of(const std2::vector<int>^ v) safe { return (*v.slice())~length; }

void slice_and_data() safe {
  std2::vector<int> v { 1, 2, 3 };
  CHECK_EQ(length_of(v), 3u);
  const [int; dyn]^ shared = v.slice();
  CHECK_EQ(shared[0] + shared[1] + shared[2], 6);
  [int; dyn]^ writable = mut v.slice();
  writable[1] = 20;
  CHECK_EQ(v[1], 20);
  unsafe {
    const int* p = v.data();
    CHECK_EQ(p[2], 3);
    int* q = mut v.data();
    q[2] = 30;
  }
  CHECK_EQ(v[2], 30);
}

void copy_constructor() safe {
  {
    std2::vector<unit::counted> v { };
    for (int i = 0; i < 4; ++i) mut v.push_back(unit::counted(i));
    int before = unit::copies();
    std2::vector<unit::counted> copy = cpy v;
    CHECK_EQ(unit::copies(), before + 4);
    CHECK_EQ(unit::live(), 8);
    CHECK_EQ(copy.size(), 4u);
    CHECK(copy.data() != v.data());
    mut copy[0].value = 99;
    CHECK_EQ(v[0].value, 0);
    mut copy.push_back(unit::counted(4));
    CHECK_EQ(v.size(), 4u);

    // Relocating a vector moves the buffer: no element is copied.
    const unit::counted* data = copy.data();
    std2::vector<unit::counted> moved = rel copy;
    CHECK(moved.data() == data);
    CHECK_EQ(unit::copies(), before + 4);

    std2::vector<unit::counted> empty { };
    std2::vector<unit::counted> empty_copy = cpy empty;
    CHECK(empty_copy.empty());

    std2::vector<std2::vector<int>> nested { };
    mut nested.push_back(std2::vector<int> { 1, 2 });
    std2::vector<std2::vector<int>> nested_copy = cpy nested;
    mut nested_copy[0].push_back(3);
    CHECK_EQ(nested[0].size(), 2u);
    CHECK_EQ(nested_copy[0].size(), 3u);
  }
  CHECK_EQ(unit::live(), 0);
}

void equality() safe {
  std2::vector<int> a { 1, 2, 3 };
  std2::vector<int> b { 1, 2, 3 };
  std2::vector<int> shorter { 1, 2 };
  std2::vector<int> different { 1, 2, 4 };
  std2::vector<int> empty { };
  std2::vector<int> empty2 { };
  CHECK(a == b);
  CHECK(!(a != b));
  CHECK(a != shorter);
  CHECK(shorter != a);
  CHECK(a != different);
  CHECK(empty == empty2);
  CHECK(a != empty);
  // Capacity plays no part.
  mut b.reserve(100);
  CHECK(a == b);
}

void ordering() safe {
  std2::vector<int> a { 1, 2, 3 };
  std2::vector<int> prefix { 1, 2 };
  std2::vector<int> bigger { 1, 3 };
  std2::vector<int> empty { };
  std2::vector<int> same { 1, 2, 3 };
  CHECK(prefix < a);
  CHECK(!(a < prefix));
  CHECK(a < bigger);
  CHECK(!(bigger < a));
  CHECK(empty < a);
  CHECK(!(a < empty));
  CHECK(!(a < same));
  CHECK(!(empty < empty));
}

int main() safe {
  default_constructed();
  initializer_list_constructed();
  with_capacity();
  push_back_and_growth();
  push_back_owning_elements();
  pop_back();
  clear();
  reserve();
  shrink_to_fit();
  subscript();
  front_and_back();
  slice_and_data();
  copy_constructor();
  equality();
  ordering();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
