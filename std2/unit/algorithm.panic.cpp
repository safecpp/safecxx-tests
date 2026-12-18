// Algorithm panics: copy between slices of different lengths, rotate about
// a position past the end, and clamp with its bounds the wrong way round.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t copy-longer 2>&1 | FileCheck %s --check-prefix=COPY
// RUN: not --crash %t copy-shorter 2>&1 | FileCheck %s --check-prefix=COPY
// RUN: not --crash %t copy-owning 2>&1 | FileCheck %s --check-prefix=COPY
// RUN: not --crash %t rotate 2>&1 | FileCheck %s --check-prefix=ROTATE
// RUN: not --crash %t rotate-empty 2>&1 | FileCheck %s --check-prefix=ROTATE
// RUN: not --crash %t clamp 2>&1 | FileCheck %s --check-prefix=CLAMP
// RUN: %t none

// COPY: copy between slices of different lengths
// ROTATE: rotate position is out-of-bounds
// CLAMP: clamp with bounds in the wrong order

#include <cstring>

#feature on safety
#include <std2.h>

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return std::strcmp(mode, name) == 0; };
  std2::vector<int> three { 1, 2, 3 };
  std2::vector<int> two { 1, 2 };
  std2::vector<int> empty { };

  if (is("copy-longer")) std2::copy(three.slice(), mut two.slice());
  if (is("copy-shorter")) std2::copy(two.slice(), mut three.slice());
  if (is("copy-owning")) {
    std2::vector<std2::string> a { };
    std2::vector<std2::string> b { };
    mut a.push_back(std2::string("a"));
    std2::copy(a.slice(), mut b.slice());
  }
  if (is("rotate")) std2::rotate(mut three.slice(), 4);
  if (is("rotate-empty")) std2::rotate(mut empty.slice(), 1);
  if (is("clamp")) return std2::clamp(5, 10, 0);
  return 0;
}
