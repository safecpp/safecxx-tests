// std2::stack and std2::priority_queue panic when top is asked of an empty
// one.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t stack 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not --crash %t stack-write 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not --crash %t stack-emptied 2>&1 | FileCheck %s --check-prefix=STACK
// RUN: not --crash %t queue 2>&1 | FileCheck %s --check-prefix=QUEUE
// RUN: not --crash %t queue-emptied 2>&1 | FileCheck %s --check-prefix=QUEUE
// RUN: %t none

// STACK: back of an empty vector
// QUEUE: front of an empty vector

#include <cstring>

#feature on safety
#include <std2.h>

int top(const std2::stack<int>^ s) safe { return *s.top(); }
int greatest(const std2::priority_queue<int>^ q) safe { return *q.top(); }

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return std::strcmp(mode, name) == 0; };
  std2::stack<int> s { };
  std2::priority_queue<int> q { };

  if (is("stack")) return top(s);
  if (is("stack-write")) *mut s.top() = 1;
  if (is("stack-emptied")) {
    mut s.push(1);
    mut s.pop();
    return top(s);
  }
  if (is("queue")) return greatest(q);
  if (is("queue-emptied")) {
    mut q.push(1);
    mut q.clear();
    return greatest(q);
  }
  return 0;
}
