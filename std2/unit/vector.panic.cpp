// std2::vector panics: a subscript, front, back, insert, remove,
// insert_range or erase outside the elements, and a capacity whose size in
// bytes does not fit.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t subscript 2>&1 | FileCheck %s --check-prefix=SUBSCRIPT
// RUN: not --crash %t subscript-end 2>&1 | FileCheck %s --check-prefix=SUBSCRIPT
// RUN: not --crash %t subscript-empty 2>&1 | FileCheck %s --check-prefix=SUBSCRIPT
// RUN: not --crash %t subscript-write 2>&1 | FileCheck %s --check-prefix=SUBSCRIPT
// RUN: not --crash %t front 2>&1 | FileCheck %s --check-prefix=FRONT
// RUN: not --crash %t front-write 2>&1 | FileCheck %s --check-prefix=FRONT
// RUN: not --crash %t back 2>&1 | FileCheck %s --check-prefix=BACK
// RUN: not --crash %t back-write 2>&1 | FileCheck %s --check-prefix=BACK
// RUN: not --crash %t insert 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t remove 2>&1 | FileCheck %s --check-prefix=REMOVE
// RUN: not --crash %t remove-empty 2>&1 | FileCheck %s --check-prefix=REMOVE
// RUN: not --crash %t insert-range 2>&1 | FileCheck %s --check-prefix=INSERT-RANGE
// RUN: not --crash %t erase-reversed 2>&1 | FileCheck %s --check-prefix=ERASE
// RUN: not --crash %t erase-past 2>&1 | FileCheck %s --check-prefix=ERASE
// RUN: not --crash %t reserve 2>&1 | FileCheck %s --check-prefix=CAPACITY
// RUN: not --crash %t with-capacity 2>&1 | FileCheck %s --check-prefix=CAPACITY
// RUN: not --crash %t resize 2>&1 | FileCheck %s --check-prefix=CAPACITY
// RUN: %t none

// SUBSCRIPT: vector subscript is out-of-bounds
// FRONT: front of an empty vector
// BACK: back of an empty vector
// INSERT: vector insert index is out-of-bounds
// REMOVE: vector remove index is out-of-bounds
// INSERT-RANGE: vector insert_range index is out-of-bounds
// ERASE: vector erase range is out-of-bounds
// CAPACITY: capacity overflow

#include <cstring>

#feature on safety
#include <std2.h>

int read(const std2::vector<int>^ v, std::size_t i) safe { return v[i]; }
int first(const std2::vector<int>^ v) safe { return *v.front(); }
int last(const std2::vector<int>^ v) safe { return *v.back(); }

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return std::strcmp(mode, name) == 0; };
  std2::vector<int> v { 1, 2, 3 };
  std2::vector<int> empty { };
  // 2^62 + 1 four-byte elements: the byte count wraps to 4.
  std::size_t wraps = (std::size_t(1) << 62) + 1;

  if (is("subscript")) return read(v, 7);
  if (is("subscript-end")) return read(v, 3);
  if (is("subscript-empty")) return read(empty, 0);
  if (is("subscript-write")) mut v[3] = 1;
  if (is("front")) return first(empty);
  if (is("front-write")) *mut empty.front() = 1;
  if (is("back")) return last(empty);
  if (is("back-write")) *mut empty.back() = 1;
  if (is("insert")) mut v.insert(4, 9);
  if (is("remove")) mut v.remove(3);
  if (is("remove-empty")) mut empty.remove(0);
  if (is("insert-range")) mut v.insert_range(4, empty.slice());
  if (is("erase-reversed")) mut v.erase(2, 1);
  if (is("erase-past")) mut v.erase(1, 4);
  if (is("reserve")) mut v.reserve(wraps);
  if (is("with-capacity")) auto big = std2::vector<int>::with_capacity(wraps);
  if (is("resize")) mut v.resize(wraps, 0);
  return 0;
}
