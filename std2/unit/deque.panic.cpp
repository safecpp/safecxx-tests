// std2::deque and std2::queue: front, back, and a subscript, insert or remove
// past the end panic, where std::deque has undefined behaviour.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t front 2>&1 | FileCheck %s --check-prefix=FRONT
// RUN: not --crash %t front-mut 2>&1 | FileCheck %s --check-prefix=FRONT
// RUN: not --crash %t back 2>&1 | FileCheck %s --check-prefix=BACK
// RUN: not --crash %t back-mut 2>&1 | FileCheck %s --check-prefix=BACK
// RUN: not --crash %t index-empty 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t index-end 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t index-mut 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t index-wrapped 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t emptied 2>&1 | FileCheck %s --check-prefix=FRONT
// RUN: not --crash %t queue-front 2>&1 | FileCheck %s --check-prefix=FRONT
// RUN: not --crash %t queue-back 2>&1 | FileCheck %s --check-prefix=BACK
// RUN: not --crash %t insert 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t remove 2>&1 | FileCheck %s --check-prefix=REMOVE
// RUN: not --crash %t remove-empty 2>&1 | FileCheck %s --check-prefix=REMOVE
// INSERT: deque insert index is out-of-bounds
// REMOVE: deque remove index is out-of-bounds
// FRONT: front of an empty deque
// BACK: back of an empty deque
// INDEX: deque subscript is out-of-bounds

#include <cstring>

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  int v = 0;
  std2::deque<int> empty{};
  std2::deque<int> two{};
  mut two.push_back(1);
  mut two.push_back(2);
  unsafe { if (!std::strcmp(mode, "front")) v = *empty.front(); }
  unsafe { if (!std::strcmp(mode, "front-mut")) *mut empty.front() = 1; }
  unsafe { if (!std::strcmp(mode, "back")) v = *empty.back(); }
  unsafe { if (!std::strcmp(mode, "back-mut")) *mut empty.back() = 1; }
  unsafe { if (!std::strcmp(mode, "index-empty")) v = empty[0]; }
  unsafe { if (!std::strcmp(mode, "insert")) mut two.insert(3, 1); }
  unsafe { if (!std::strcmp(mode, "remove")) mut two.remove(2); }
  unsafe { if (!std::strcmp(mode, "remove-empty")) mut empty.remove(0); }
  unsafe { if (!std::strcmp(mode, "index-end")) v = two[2]; }
  unsafe { if (!std::strcmp(mode, "index-mut")) mut two[5] = 1; }
  unsafe {
    if (!std::strcmp(mode, "index-wrapped")) {
      // The buffer has room past the last element; the bound is the size.
      std2::deque<int> d{};
      for (int i = 0; i < 4; ++i) mut d.push_back(i);
      mut d.pop_front();
      mut d.pop_front();
      mut d.push_back(4);
      v = d[3];
    }
  }
  unsafe {
    if (!std::strcmp(mode, "emptied")) {
      mut two.pop_front();
      mut two.pop_back();
      v = *two.front();
    }
  }
  std2::queue<int> q{};
  unsafe { if (!std::strcmp(mode, "queue-front")) v = *q.front(); }
  unsafe { if (!std::strcmp(mode, "queue-back")) v = *q.back(); }
  return v;
}
