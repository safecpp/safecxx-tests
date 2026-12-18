// When memory runs out, box, rc and arc panic instead of keeping a null
// pointer (Rust aborts on allocation failure). The nothrow operator new is
// replaced here so that it fails on request.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s --check-prefix=OK
// RUN: not --crash %t box 2>&1 | FileCheck %s --check-prefix=FAIL
// RUN: not --crash %t rc 2>&1 | FileCheck %s --check-prefix=FAIL
// RUN: not --crash %t arc 2>&1 | FileCheck %s --check-prefix=FAIL
// RUN: not --crash %t box-copy 2>&1 | FileCheck %s --check-prefix=FAIL

#include <cstdlib>
#include <cstring>
#include <new>

static bool fail_allocations = false;

void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_allocations ? nullptr : std::malloc(n);
}

#feature on safety
#include <std2.h>

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  if (std::strcmp(mode, "box-copy") == 0) {
    std2::box<int> b(1);
    fail_allocations = true;
    std2::box<int> c = cpy b;
    return *c;
  }
  fail_allocations = argc > 1;
  if (std::strcmp(mode, "box") == 0) { std2::box<int> b(1); return *b; }
  if (std::strcmp(mode, "rc") == 0) { std2::rc<int> r(1); return 2; }
  if (std::strcmp(mode, "arc") == 0) { std2::arc<int> a(1); return 3; }
  std2::box<int> b(5);
  printf("allocated %d\n", *b);
  // OK: allocated 5
  // FAIL: memory allocation failed
  return 0;
}
