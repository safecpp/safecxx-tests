// In the GNU modes __int128 is an integral type, so std2::to_string accepts
// it; the text must be the whole decimal value, up to 40 characters. See
// UNSAFE_AUDIT.md, B6.
// XFAIL: *
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=gnu++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

void signed_values() safe {
  __int128 big = static_cast<__int128>(1) << 100;
  CHECK(std2::to_string(big) ==
        std2::string_view("1267650600228229401496703205376"));
  __int128 max = static_cast<__int128>(~static_cast<unsigned __int128>(0) >> 1);
  CHECK(std2::to_string(max) ==
        std2::string_view("170141183460469231731687303715884105727"));
  __int128 min = -max - 1;
  CHECK(std2::to_string(min) ==
        std2::string_view("-170141183460469231731687303715884105728"));
  CHECK(std2::to_string(static_cast<__int128>(-42)) == std2::string_view("-42"));
}

void unsigned_values() safe {
  unsigned __int128 max = ~static_cast<unsigned __int128>(0);
  CHECK(std2::to_string(max) ==
        std2::string_view("340282366920938463463374607431768211455"));
  CHECK(std2::to_string(static_cast<unsigned __int128>(0)) == std2::string_view("0"));
}

int main() safe {
  signed_values();
  unsigned_values();
  return 0;
}
