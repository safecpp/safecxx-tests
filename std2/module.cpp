// The std2 module that ships with the compiler. It exports everything
// <std2.h> declares and none of the standard headers behind it. Safe code is
// checked as it is with the header: at compile time, and by the panics in the
// templates an importer instantiates. Its entities are the header's, so files
// that import it and files that include the header link into one program and
// pass std2 types to each other. In one file, std2's own headers go before the
// import, and standard headers on either side of it.
// REQUIRES: safecxx, split-file, safecxx-std2, std2-header
// RUN: rm -rf %t && mkdir -p %t && split-file %s %t
// RUN: %safecxx -std=c++20 -Werror --precompile %std2_module -o %t/std2.pcm
// RUN: %safecxx -std=c++20 -c %t/std2.pcm -o %t/std2.o
// RUN: %safecxx -std=c++20 -fmodule-file=std2=%t/std2.pcm -c %t/import.cpp -o %t/import.o
// RUN: %safecxx -std=c++20 -fmodule-file=std2=%t/std2.pcm -c %t/both.cpp -o %t/both.o
// RUN: %safecxx -std=c++20 -fmodule-file=std2=%t/std2.pcm -c %t/std-after.cpp -o %t/std-after.o
// RUN: %safecxx -std=c++20 -c %t/include.cpp -o %t/include.o
// RUN: %safecxx %t/import.o %t/include.o %t/both.o %t/std-after.o %t/std2.o -lstdc++ -lm -lpthread -o %t/run
// RUN: %t/run | FileCheck %t/import.cpp
// RUN: not --crash %t/run panic 2>&1 | FileCheck %t/import.cpp --check-prefix=PANIC
// RUN: %safecxx -std=c++20 -fmodule-file=std2=%t/std2.pcm -fsyntax-only -Xclang -verify %t/errors.cpp

//--- import.cpp
#feature on safety
import std2;

// Defined in a file that includes the header.
std2::vector<int> doubled(const std2::vector<int>^ v) safe;
int from_both(std2::string s) safe;
int from_std_after(std2::string s) safe;

int main(int argc, char** argv) safe {
  std2::vector<int> v = {};
  mut v.push_back(3);
  mut v.push_back(4);
  for (int x : doubled(^const v)) std2::println(x);
  // CHECK: 6
  // CHECK-NEXT: 8

  std2::map<int, std2::string> m = {};
  mut m.insert(1, std2::string("one"));
  std2::println(m[1]);
  // CHECK-NEXT: one
  std2::println(from_both(std2::string("four")) + from_std_after(std2::string("one")));
  // CHECK-NEXT: 7
  std2::println("{} {}", 1, true);
  // CHECK-NEXT: 1 true

  std2::arc<std2::mutex<int>> total(std2::mutex<int>(0));
  std2::thread t(+[](std2::arc<std2::mutex<int>> total) safe {
    auto guard = total->lock();
    mut *guard = 5;
  }, cpy total);
  (rel t).join();
  std2::println(*total->lock());
  // CHECK-NEXT: 5

  // PANIC: vector subscript is out-of-bounds
  if (argc > 1) std2::println(v[2]);
  return 0;
}

//--- include.cpp
#feature on safety
#include <std2.h>

std2::vector<int> doubled(const std2::vector<int>^ v) safe {
  std2::vector<int> out = {};
  for (int x : v) mut out.push_back(2 * x);
  return rel out;
}

//--- both.cpp
#feature on safety
#include <std2.h>
#include <string>
import std2;

int from_both(std2::string s) safe { return (int)s.size(); }

//--- std-after.cpp
#feature on safety
import std2;
#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

int from_std_after(std2::string s) safe {
  int n = (int)s.size();
  unsafe {
    std::vector<std::string> v { "b", "a" };
    std::sort(mut v.begin(), mut v.end());
    if (v[0] != "a") n = 0;
  }
  return n;
}

//--- errors.cpp
#feature on safety
import std2;

int invalidated() safe {
  std2::vector<int> v = {};
  mut v.push_back(1);
  const int^ first = v[0]; // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  return *first; // expected-note {{borrow later used here}}
}

void unsafe_call(int* p) safe {
  std2::box<int> b(1);
  *p = *b; // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
           // expected-note {{wrap the statement in an 'unsafe' block}}
}

// The standard headers behind std2 are not exported.
std::string s; // expected-error {{'string' must be declared before it is used}}
int n = strlen("a"); // expected-error {{'strlen' must be declared before it is used}}
// expected-note@*:* 2 {{declaration here is not visible}}
