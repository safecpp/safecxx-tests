// std2::exit may be called by several threads: the first call ends the
// program and the others wait. A call by a destructor that runs because the
// program is exiting panics. read_line keeps a carriage return that no line
// feed follows.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -g %s -lstdc++ -lpthread -o %t
// RUN: not %t threads
// RUN: not --crash %t again 2>&1 | FileCheck %s
// RUN: printf 'one\r\ntwo\r' | %t lines
// CHECK: exit called while the program is exiting

#include "Inputs/check.h"
#include <cstring>

#feature on safety

struct exits_again {
  ~exits_again() safe { std2::exit(2); }
};

int main(int argc, char** argv) safe {
  unsafe { std2::string_view mode(std2::slice_from_raw_parts(argv[1], std::strlen(argv[1]))); }
  if (mode == "threads") {
    std2::vector<std2::thread> all{};
    for (int i = 0; i < 8; ++i)
      mut all.push_back(std2::thread([]() safe { std2::exit(1); }));
    std2::exit(1);
  }
  if (mode == "again") {
    static exits_again object{};
    std2::exit(0);
  }
  CHECK(std2::read_line().or_panic().or_panic() == "one");
  CHECK(std2::read_line().or_panic().or_panic() == "two\r");
}
