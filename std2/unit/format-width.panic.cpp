// A width taken from an argument must be an integer. From C++26 the
// standard library's format string check rejects any other type when the
// call is compiled; before C++26 it finds it when formatting, and
// std2::format panics. libc++ rejects it when compiling in every mode, so the
// run is only for libstdc++.
// REQUIRES: safecxx, libstdc++
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t 2>&1 | FileCheck %s
// RUN: %safecxx -std=c++2c -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s
// CHECK: formatting failed

#feature on safety
#include <std2.h>

int main() safe {
  int n = 42;
  double width = 6.0;
#if __cplusplus > 202302L
  // expected-error@+2 {{is not a constant expression}}
#endif
  std2::string s = std2::format("[{:{}}]", n, width);
  std2::println(s.str());
  return 0;
}
