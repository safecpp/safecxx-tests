// std2::stack: push, pop, top (read and write), size, empty, clear and the
// copy constructor.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

int top_of(const std2::stack<int>^ s) safe { return *s.top(); }

void push_pop_top() safe {
  std2::stack<int> s { };
  CHECK(s.empty());
  CHECK_EQ(s.size(), 0u);
  CHECK(mut s.pop().is_none());
  mut s.push(1);
  mut s.push(2);
  mut s.push(3);
  CHECK_EQ(s.size(), 3u);
  CHECK(!s.empty());
  CHECK_EQ(top_of(s), 3);
  *mut s.top() = 30;
  CHECK_EQ(top_of(s), 30);
  // Last in, first out.
  CHECK_EQ(mut s.pop().or_panic(), 30);
  CHECK_EQ(mut s.pop().or_panic(), 2);
  CHECK_EQ(top_of(s), 1);
  CHECK_EQ(mut s.pop().or_panic(), 1);
  CHECK(mut s.pop().is_none());
  CHECK(s.empty());
  // Usable again once empty.
  mut s.push(9);
  CHECK_EQ(top_of(s), 9);
}

void clear_and_drop() safe {
  {
    std2::stack<unit::counted> s { };
    for (int i = 0; i < 5; ++i) mut s.push(unit::counted(i));
    CHECK_EQ(unit::live(), 5);
    {
      unit::counted top = mut s.pop().or_panic();
      CHECK_EQ(top.value, 4);
    }
    CHECK_EQ(unit::live(), 4);
    mut s.clear();
    CHECK_EQ(unit::live(), 0);
    CHECK(s.empty());
    mut s.clear();
    mut s.push(unit::counted(7));
    mut s.push(unit::counted(8));
  }
  CHECK_EQ(unit::live(), 0);
}

void copy() safe {
  {
    std2::stack<unit::counted> s { };
    mut s.push(unit::counted(1));
    mut s.push(unit::counted(2));
    int before = unit::copies();
    std2::stack<unit::counted> c = cpy s;
    CHECK_EQ(unit::copies(), before + 2);
    CHECK_EQ(c.size(), 2u);
    mut c.push(unit::counted(3));
    mut c.top().value = 33;
    CHECK_EQ(s.size(), 2u);
    CHECK_EQ(s.top().value, 2);
    CHECK_EQ(mut c.pop().or_panic().value, 33);
    CHECK_EQ(mut c.pop().or_panic().value, 2);
    // A stack of stacks copies all the way down.
    std2::stack<std2::stack<int>> nested { };
    mut nested.push(std2::stack<int> { });
    mut nested.top().push(5);
    std2::stack<std2::stack<int>> nested_copy = cpy nested;
    mut nested_copy.top().push(6);
    CHECK_EQ(nested.top().size(), 1u);
    CHECK_EQ(nested_copy.top().size(), 2u);
  }
  CHECK_EQ(unit::live(), 0);
}

int main() safe {
  push_pop_top();
  clear_and_drop();
  copy();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
