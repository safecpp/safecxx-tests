// std2.h is one of the compiler's resource headers: <std2.h> is found with no
// include path, the file sits in the resource directory, and including it
// twice is harmless.
// REQUIRES: safecxx, safecxx-std2, std2-header
// RUN: %safecxx -std=c++20 -fsyntax-only -H %s 2>&1 | FileCheck %s --check-prefix=PATH
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

// PATH: {{^\. .*}}lib{{.*}}clang{{.*}}include{{[/\\]}}std2.h

#feature on safety
#include <std2.h>
#include <std2.h>

int main() safe {
  std2::vector<int> v { };
  mut v.push_back(40);
  mut v.push_back(2);
  // CHECK: 42
  std2::println(v[0] + v[1]);
  return 0;
}
