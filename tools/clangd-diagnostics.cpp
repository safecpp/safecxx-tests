// clangd built with the fork reports Safe C++ errors, after a preamble that
// holds the '#feature' directive. The borrow checker skips a file with other
// errors, as the compiler does, so each part is checked on its own. clangd
// --check exits non-zero when it finds errors. Configuration files are off,
// so that a .clangd above the output directory or the user's own can't hide
// the errors.
// REQUIRES: safecxx, clangd
// RUN: rm -rf %t && mkdir -p %t/unsafe %t/borrow
// RUN: cp %s %t/unsafe/input.cpp
// RUN: echo '-std=c++20' > %t/unsafe/compile_flags.txt
// RUN: echo '-DUNSAFE' >> %t/unsafe/compile_flags.txt
// RUN: not %clangd --enable-config=0 --check=%t/unsafe/input.cpp 2>&1 | FileCheck %s --check-prefix=UNSAFE
// RUN: cp %s %t/borrow/input.cpp
// RUN: echo '-std=c++20' > %t/borrow/compile_flags.txt
// RUN: not %clangd --enable-config=0 --check=%t/borrow/input.cpp 2>&1 | FileCheck %s --check-prefix=BORROW

#feature on safety
#include <cstddef>

#ifdef UNSAFE
int deref(int* p) safe {
  return *p;
  // UNSAFE: [safe_context_unsafe_operation] Line [[@LINE-1]]: dereferencing a pointer is unsafe in a safe context
}
// UNSAFE: All checks completed, 1 errors
#else
auto pick/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a {
  return y;
  // BORROW: [safecxx_lifetime_too_short] Line [[@LINE-1]]: lifetime may not live long enough: /b must outlive /a
}
// BORROW: All checks completed, 1 errors
#endif
