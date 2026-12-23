// Slice panics: a subslice whose range is reversed or runs past the end, a
// split_at past the end, chunks and windows of size zero, and a subscript
// outside a slice or a built-in array.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t reversed 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t past-end 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t begin-past-end 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t write 2>&1 | FileCheck %s --check-prefix=SUBSLICE
// RUN: not --crash %t slice-subscript 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t slice-subscript-write 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t empty-subscript 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t array-subscript 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t split-at 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t chunks 2>&1 | FileCheck %s --check-prefix=CHUNKS
// RUN: not --crash %t windows 2>&1 | FileCheck %s --check-prefix=WINDOWS
// RUN: %t none

// SUBSLICE: subslice out of range
// INDEX: subscript is out-of-range
// SPLIT: split_at out of range
// CHUNKS: chunks of size zero
// WINDOWS: windows of size zero

#include <cstring>

#feature on safety
#include <std2.h>

int read(const [int; dyn]^ s, std::size_t i) safe { return s[i]; }
void write([int; dyn]^ s, std::size_t i) safe { s[i] = 0; }
int element(const [int; 3]^ a, std::size_t i) safe { return a[i]; }

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return std::strcmp(mode, name) == 0; };
  std2::vector<int> v { 1, 2, 3 };
  [int; 3] a { 1, 2, 3 };

  if (is("reversed")) return read(std2::subslice(v.slice(), 2, 1), 0);
  if (is("past-end")) return read(std2::subslice(v.slice(), 1, 4), 0);
  if (is("begin-past-end")) return read(std2::subslice(v.slice(), 4, 4), 0);
  if (is("write")) write(std2::subslice(mut v.slice(), 0, 9), 0);
  if (is("split-at")) return read(std2::split_at(v.slice(), 4).first, 0);
  if (is("chunks")) std2::chunks(v.slice(), 0);
  if (is("windows")) std2::windows(v.slice(), 0);
  if (is("slice-subscript")) return read(v.slice(), 3);
  if (is("slice-subscript-write")) write(mut v.slice(), 3);
  // An in-range subslice still checks subscripts against its own length.
  if (is("empty-subscript")) return read(std2::subslice(v.slice(), 1, 1), 0);
  if (is("array-subscript")) return element(^const a, 3);
  return 0;
}
