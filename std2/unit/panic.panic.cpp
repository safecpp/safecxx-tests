// std2::panic and panic_bounds print where they were called, the function
// and the message, then abort; allocated_or_panic and allocate_array panic
// when there is no memory or the size overflows.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t panic 2>&1 | FileCheck %s --check-prefix=PANIC
// RUN: not --crash %t panic-view 2>&1 | FileCheck %s --check-prefix=VIEW
// RUN: not --crash %t panic-at 2>&1 | FileCheck %s --check-prefix=AT
// RUN: not --crash %t bounds 2>&1 | FileCheck %s --check-prefix=BOUNDS
// RUN: not --crash %t bounds-at 2>&1 | FileCheck %s --check-prefix=BOUNDS-AT
// RUN: not --crash %t null 2>&1 | FileCheck %s --check-prefix=NULL
// RUN: not --crash %t overflow 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not --crash %t no-memory 2>&1 | FileCheck %s --check-prefix=NOMEM

#include <cstring>

#include "Inputs/check.h"

#feature on safety

bool is(const char* mode, const char* want) { return std::strcmp(mode, want) == 0; }

// PANIC: panic.panic.cpp:[[# @LINE + 4]]:{{[0-9]+}}
// PANIC-NEXT: plain_panic
// PANIC-NEXT: something went wrong
void plain_panic() safe {
  std2::panic("something went wrong");
}

// The message is a view: only its own units are printed.
// VIEW: view_panic
// VIEW-NEXT: {{^}}cut{{$}}
void view_panic() safe {
  std2::string_view text = "cut here";
  std2::panic(text.substr(0, 3));
}

// AT: elsewhere.cpp:7:9
// AT-NEXT: some_function
// AT-NEXT: reported from a given place
void panic_at() safe {
  std2::panic("reported from a given place",
              std2::source_location::current("elsewhere.cpp", "some_function", 7, 9));
}

// BOUNDS: panic.panic.cpp:[[# @LINE + 4]]:{{[0-9]+}}
// BOUNDS-NEXT: bounds
// BOUNDS-NEXT: index out of range
void bounds() safe {
  std2::panic_bounds("index out of range");
}

// BOUNDS-AT: table.cpp:3:1
// BOUNDS-AT-NEXT: lookup
// BOUNDS-AT-NEXT: row out of range
void bounds_at() safe {
  std2::panic_bounds("row out of range",
                     std2::source_location::current("table.cpp", "lookup", 3, 1));
}

// NULL: memory allocation failed
void null_pointer() safe {
  int* p = nullptr;
  std2::allocated_or_panic(p);
}

// A count times a size that doesn't fit in size_t.
// OVERFLOW: capacity overflow
void overflow() safe {
  std2::allocate_array((std::size_t(1) << 62) + 1, 4);
}

// A size that fits in size_t and that no machine has.
// NOMEM: memory allocation failed
void no_memory() safe {
  std2::allocate_array(std::size_t(1) << 62, 1);
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe {
    if (is(mode, "panic")) plain_panic();
    if (is(mode, "panic-view")) view_panic();
    if (is(mode, "panic-at")) panic_at();
    if (is(mode, "bounds")) bounds();
    if (is(mode, "bounds-at")) bounds_at();
    if (is(mode, "null")) null_pointer();
    if (is(mode, "overflow")) overflow();
    if (is(mode, "no-memory")) no_memory();
  }
  return 0;
}
