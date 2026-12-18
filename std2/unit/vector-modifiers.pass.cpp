// std2::vector, changing the contents: insert, remove, erase, truncate,
// resize, append, append_range, insert_range, retain, dedup and contains.
// Every element removed is dropped exactly once and in order.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

std2::vector<int> numbers(int n) safe {
  std2::vector<int> v { };
  for (int i = 0; i < n; ++i) mut v.push_back(i);
  return rel v;
}

std2::vector<unit::counted> counted(int n) safe {
  std2::vector<unit::counted> v { };
  for (int i = 0; i < n; ++i) mut v.push_back(unit::counted(i));
  return rel v;
}

bool is(const std2::vector<int>^ v, std2::vector<int> want) safe {
  return *v == want;
}

void insert() safe {
  std2::vector<int> v { };
  mut v.insert(0, 2);            // into an empty vector
  mut v.insert(0, 1);            // at the front
  mut v.insert(2, 4);            // at the end
  mut v.insert(2, 3);            // in the middle
  CHECK(is(v, std2::vector<int> { 1, 2, 3, 4 }));
  // At capacity: the insert grows the buffer first.
  mut v.shrink_to_fit();
  CHECK_EQ(v.capacity(), v.size());
  mut v.insert(1, 9);
  CHECK(is(v, std2::vector<int> { 1, 9, 2, 3, 4 }));
  {
    std2::vector<std2::string> s { };
    mut s.push_back(std2::string("b"));
    mut s.insert(0, std2::string("a"));
    mut s.insert(2, std2::string("c"));
    CHECK(s[0] == std2::string_view("a"));
    CHECK(s[1] == std2::string_view("b"));
    CHECK(s[2] == std2::string_view("c"));
  }
}

void remove() safe {
  {
    std2::vector<unit::counted> v = counted(5);
    CHECK_EQ(mut v.remove(0).value, 0);     // first
    CHECK_EQ(mut v.remove(3).value, 4);     // last
    CHECK_EQ(mut v.remove(1).value, 2);     // middle
    CHECK_EQ(v.size(), 2u);
    CHECK_EQ(v[0].value, 1);
    CHECK_EQ(v[1].value, 3);
    CHECK_EQ(unit::live(), 2);
    mut v.remove(0);
    mut v.remove(0);
    CHECK(v.empty());
  }
  CHECK_EQ(unit::live(), 0);
}

void erase() safe {
  std2::vector<int> v = numbers(8);
  mut v.erase(2, 2);                       // an empty range does nothing
  CHECK_EQ(v.size(), 8u);
  mut v.erase(8, 8);                       // also at the end
  CHECK_EQ(v.size(), 8u);
  mut v.erase(1, 3);                       // the middle
  CHECK(is(v, std2::vector<int> { 0, 3, 4, 5, 6, 7 }));
  mut v.erase(0, 1);                       // the front
  CHECK(is(v, std2::vector<int> { 3, 4, 5, 6, 7 }));
  mut v.erase(3, 5);                       // the tail
  CHECK(is(v, std2::vector<int> { 3, 4, 5 }));
  mut v.erase(0, 3);                       // everything
  CHECK(v.empty());
  {
    std2::vector<unit::counted> c = counted(6);
    mut c.erase(1, 4);
    CHECK_EQ(unit::live(), 3);
    CHECK_EQ(c[0].value, 0);
    CHECK_EQ(c[1].value, 4);
    CHECK_EQ(c[2].value, 5);
  }
  CHECK_EQ(unit::live(), 0);
}

void truncate() safe {
  {
    std2::vector<unit::counted> v = counted(5);
    std::size_t capacity = v.capacity();
    mut v.truncate(9);                     // longer than the vector: nothing
    mut v.truncate(5);
    CHECK_EQ(v.size(), 5u);
    mut v.truncate(2);
    CHECK_EQ(v.size(), 2u);
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(v[1].value, 1);
    CHECK_EQ(v.capacity(), capacity);
    mut v.truncate(0);
    CHECK(v.empty());
    CHECK_EQ(unit::live(), 0);
  }
}

void resize() safe {
  std2::vector<int> v { };
  mut v.resize(3, 7);
  CHECK(is(v, std2::vector<int> { 7, 7, 7 }));
  mut v.resize(3, 9);                      // same size: nothing changes
  CHECK(is(v, std2::vector<int> { 7, 7, 7 }));
  mut v.resize(5, 1);
  CHECK(is(v, std2::vector<int> { 7, 7, 7, 1, 1 }));
  mut v.resize(1, 0);
  CHECK(is(v, std2::vector<int> { 7 }));
  mut v.resize(0, 0);
  CHECK(v.empty());
  {
    // Growing by n makes n - 1 copies and takes the value itself for the
    // last; shrinking drops the value passed in.
    std2::vector<unit::counted> c { };
    int before = unit::copies();
    mut c.resize(4, unit::counted(3));
    CHECK_EQ(unit::copies(), before + 3);
    CHECK_EQ(unit::live(), 4);
    mut c.resize(1, unit::counted(8));
    CHECK_EQ(unit::copies(), before + 3);
    CHECK_EQ(unit::live(), 1);
    CHECK_EQ(c[0].value, 3);
  }
  CHECK_EQ(unit::live(), 0);
}

void append_range() safe {
  std2::vector<int> v { 1 };
  std2::vector<int> more { 2, 3 };
  std2::vector<int> none { };
  mut v.append_range(more.slice());
  mut v.append_range(none.slice());
  CHECK(is(v, std2::vector<int> { 1, 2, 3 }));
  // The source keeps its elements.
  CHECK_EQ(more.size(), 2u);
  // Appending a copy of itself, through a copy of the vector.
  std2::vector<int> self_copy = cpy v;
  mut v.append_range(self_copy.slice());
  CHECK(is(v, std2::vector<int> { 1, 2, 3, 1, 2, 3 }));
  {
    std2::vector<unit::counted> a = counted(2);
    std2::vector<unit::counted> b = counted(3);
    int before = unit::copies();
    mut a.append_range(b.slice());
    CHECK_EQ(unit::copies(), before + 3);
    CHECK_EQ(unit::live(), 8);
    CHECK_EQ(a[4].value, 2);
  }
  CHECK_EQ(unit::live(), 0);
}

// append takes the other vector's elements: nothing is copied.
void append() safe {
  {
    std2::vector<unit::counted> a = counted(2);
    std2::vector<unit::counted> b = counted(3);
    int before = unit::copies();
    mut a.append(rel b);
    CHECK_EQ(unit::copies(), before);
    CHECK_EQ(unit::live(), 5);
    CHECK_EQ(a.size(), 5u);
    CHECK_EQ(a[2].value, 0);
    CHECK_EQ(a[4].value, 2);
    // An empty vector on either side.
    mut a.append(std2::vector<unit::counted> { });
    CHECK_EQ(a.size(), 5u);
    std2::vector<unit::counted> empty { };
    mut empty.append(rel a);
    CHECK_EQ(empty.size(), 5u);
    CHECK_EQ(unit::live(), 5);
  }
  CHECK_EQ(unit::live(), 0);
}

void insert_range() safe {
  std2::vector<int> v { 1, 5 };
  std2::vector<int> middle { 2, 3, 4 };
  std2::vector<int> none { };
  mut v.insert_range(1, middle.slice());
  CHECK(is(v, std2::vector<int> { 1, 2, 3, 4, 5 }));
  mut v.insert_range(0, none.slice());
  mut v.insert_range(5, none.slice());
  CHECK_EQ(v.size(), 5u);
  std2::vector<int> zero { 0 };
  std2::vector<int> six { 6 };
  mut v.insert_range(0, zero.slice());     // at the front
  mut v.insert_range(6, six.slice());      // at the end
  CHECK(is(v, std2::vector<int> { 0, 1, 2, 3, 4, 5, 6 }));
  {
    std2::vector<unit::counted> a = counted(2);
    std2::vector<unit::counted> b = counted(2);
    int before = unit::copies();
    mut a.insert_range(1, b.slice());
    CHECK_EQ(unit::copies(), before + 2);
    CHECK_EQ(unit::live(), 6);
    CHECK_EQ(a[0].value, 0);
    CHECK_EQ(a[1].value, 0);
    CHECK_EQ(a[2].value, 1);
    CHECK_EQ(a[3].value, 1);
  }
  CHECK_EQ(unit::live(), 0);
}

void retain() safe {
  std2::vector<int> v = numbers(10);
  mut v.retain([](const int^ x) safe { return *x % 2 == 0; });
  CHECK(is(v, std2::vector<int> { 0, 2, 4, 6, 8 }));
  mut v.retain([](const int^ x) safe { return true; });
  CHECK_EQ(v.size(), 5u);
  mut v.retain([](const int^ x) safe { return false; });
  CHECK(v.empty());
  mut v.retain([](const int^ x) safe { return true; });   // on an empty vector
  CHECK(v.empty());
  {
    std2::vector<unit::counted> c = counted(9);
    int before = unit::copies();
    // Keep the first, drop a run, keep one in the middle, drop the last.
    mut c.retain([](const unit::counted^ x) safe { return x->value == 0 || x->value == 5; });
    CHECK_EQ(unit::live(), 2);
    CHECK_EQ(c.size(), 2u);
    CHECK_EQ(c[0].value, 0);
    CHECK_EQ(c[1].value, 5);
    CHECK_EQ(unit::copies(), before);
  }
  CHECK_EQ(unit::live(), 0);
}

void dedup() safe {
  std2::vector<int> v { 1, 1, 2, 3, 3, 3, 1, 4, 4 };
  mut v.dedup();
  // Only adjacent repeats go: the later 1 stays.
  CHECK(is(v, std2::vector<int> { 1, 2, 3, 1, 4 }));
  mut v.dedup();
  CHECK_EQ(v.size(), 5u);
  std2::vector<int> same { 7, 7, 7, 7 };
  mut same.dedup();
  CHECK(is(same, std2::vector<int> { 7 }));
  std2::vector<int> one { 7 };
  mut one.dedup();
  CHECK_EQ(one.size(), 1u);
  std2::vector<int> empty { };
  mut empty.dedup();
  CHECK(empty.empty());
  {
    std2::vector<unit::counted> c { };
    for (int i = 0; i < 8; ++i) mut c.push_back(unit::counted(i / 3));
    mut c.dedup();
    CHECK_EQ(c.size(), 3u);
    CHECK_EQ(unit::live(), 3);
    CHECK_EQ(c[2].value, 2);
  }
  CHECK_EQ(unit::live(), 0);
}

void contains() safe {
  std2::vector<int> v { 3, 1, 2 };
  int one = 1;
  int nine = 9;
  CHECK(v.contains(one));
  CHECK(!v.contains(nine));
  std2::vector<int> empty { };
  CHECK(!empty.contains(one));
  std2::vector<std2::string> names { };
  mut names.push_back(std2::string("ada"));
  std2::string ada("ada");
  std2::string bob("bob");
  CHECK(names.contains(ada));
  CHECK(!names.contains(bob));
}

int main() safe {
  insert();
  remove();
  erase();
  truncate();
  resize();
  append_range();
  append();
  insert_range();
  retain();
  dedup();
  contains();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
