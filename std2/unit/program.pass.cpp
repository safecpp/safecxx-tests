// std2::args, env_var and exit, thread::hardware_concurrency, and assert and
// std's mathematical functions in safe code.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -lpthread -lm -o %t
// RUN: env STD2_TEST=value STD2_EMPTY= %t check one "two words" "" | FileCheck %s
// RUN: not %t status
// RUN: not --crash %t assert 2>&1 | FileCheck %s --check-prefix=ASSERT
// RUN: %safecxx -std=c++20 -DNDEBUG %s -lstdc++ -lpthread -lm -o %t.ndebug
// RUN: %t.ndebug assert

// CHECK: flushed
// ASSERT: {{.*}}program.pass.cpp{{.*}}args.size() == 9

#include "Inputs/check.h"
#include <cassert>
#include <cmath>
#include <cstdlib>

#feature on safety

using sv = std2::string_view;
using std2::env_error;

void environment() safe {
  CHECK(std2::env_var("STD2_TEST").or_panic().str() == "value");
  CHECK(std2::env_var("STD2_EMPTY").or_panic().str() == "");
  CHECK(std2::env_var("STD2_MISSING").err_or_panic() == env_error::not_present);
  CHECK(std2::env_var("").err_or_panic() == env_error::not_present);
  // Not cut at the null character.
  CHECK(std2::env_var("STD2_TEST\0X").err_or_panic() == env_error::not_present);
  unsafe { setenv("STD2_BAD", "\xff", 1); }
  CHECK(std2::env_var("STD2_BAD").err_or_panic() == env_error::not_utf8);
  env_error e = env_error::not_present;
  CHECK(e.std2::error::message().str() == "environment variable not found");
}

int main() safe {
  std2::vector<sv> args = std2::args();
  CHECK(args.size() >= 2);
  if (args[1] == "status") std2::exit(3);
  if (args[1] == "assert") {
    assert(args.size() == 9);
    return 0;
  }
  CHECK(args.size() == 5);
  CHECK(args[0].ends_with("program.pass.cpp.tmp"));
  CHECK(args[2] == "one" && args[3] == "two words" && args[4] == "");
  environment();
  CHECK(std2::thread::hardware_concurrency() >= 1);
  CHECK(std::sqrt(9.0) == 3 && std::hypot(3.0, 4.0) == 5);
  std2::print("flushed");
  std2::exit(0);
}
