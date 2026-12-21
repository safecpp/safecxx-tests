// std2::println, print, eprint and eprintln: every overload (bool as a
// word), and which stream each writes to.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t > %t.out 2> %t.err
// RUN: FileCheck %s --check-prefix=OUT --match-full-lines --strict-whitespace < %t.out
// RUN: FileCheck %s --check-prefix=ERR --match-full-lines --strict-whitespace < %t.err

#include <string>

#include "Inputs/check.h"

#feature on safety

void println_text() safe {
  std2::println("literal");
  std2::println(std2::string_view("view"));
  std2::string owned("owned");
  std2::println(owned.str());
  std2::println("");
  std2::println("café €");
  // Only the view's units are written, not what follows them.
  std2::println(std2::string_view("cut here").substr(0, 3));
  unsafe { std::string legacy("std string"); }
  std2::println(legacy);
// OUT:literal
// OUT-NEXT:view
// OUT-NEXT:owned
// OUT-EMPTY:
// OUT-NEXT:café €
// OUT-NEXT:cut
// OUT-NEXT:std string
}

void println_integers() safe {
  std2::println(static_cast<signed char>(-5));
  std2::println(static_cast<short>(-300));
  std2::println(-70000);
  std2::println(-5000000000L);
  std2::println(-9223372036854775807LL - 1);
  std2::println(static_cast<unsigned char>(250));
  std2::println(static_cast<unsigned short>(65535));
  std2::println(4294967295u);
  std2::println(18446744073709551615ul);
  std2::println(18446744073709551615ull);
// OUT-NEXT:-5
// OUT-NEXT:-300
// OUT-NEXT:-70000
// OUT-NEXT:-5000000000
// OUT-NEXT:-9223372036854775808
// OUT-NEXT:250
// OUT-NEXT:65535
// OUT-NEXT:4294967295
// OUT-NEXT:18446744073709551615
// OUT-NEXT:18446744073709551615
}

void println_floats() safe {
  std2::println(1.5f);
  std2::println(-2.25);
  std2::println(0.0);
  std2::println(3.5L);
  std2::println(1e10);
// OUT-NEXT:1.500000
// OUT-NEXT:-2.250000
// OUT-NEXT:0.000000
// OUT-NEXT:3.500000
// OUT-NEXT:10000000000.000000
}

// print adds no newline, so these make one line.
void print_all() safe {
  std2::print("a");
  std2::print(std2::string_view("b"));
  std2::print("");
  std2::print(static_cast<signed char>(-1));
  std2::print(static_cast<short>(2));
  std2::print(3);
  std2::print(-4L);
  std2::print(5LL);
  std2::print(static_cast<unsigned char>(6));
  std2::print(static_cast<unsigned short>(7));
  std2::print(8u);
  std2::print(9ul);
  std2::print(10ull);
  std2::print(" ");
  std2::print(1.5f);
  std2::print(" ");
  std2::print(-2.5);
  std2::print(" ");
  std2::print(3.25L);
  std2::println("");
// OUT-NEXT:ab-123-45678910 1.500000 -2.500000 3.250000
}

void eprint_all() safe {
  std2::eprint("warning: ");
  std2::eprint(std2::string_view("x="));
  std2::eprint(-7);
  std2::eprint(8u);
  std2::eprint(static_cast<short>(9));
  std2::eprint(10L);
  std2::eprint(" ");
  std2::eprint(0.5f);
  std2::eprint(" ");
  std2::eprint(0.25);
  std2::eprint(" ");
  std2::eprint(0.125L);
  std2::eprintln("");
// ERR:warning: x=-78910 0.500000 0.250000 0.125000
}

void eprintln_all() safe {
  std2::eprintln("literal");
  std2::eprintln(std2::string_view("view"));
  std2::eprintln("");
  std2::eprintln(-42);
  std2::eprintln(42u);
  std2::eprintln(static_cast<signed char>(-3));
  std2::eprintln(static_cast<unsigned char>(3));
  std2::eprintln(123456789012LL);
  std2::eprintln(18446744073709551615ull);
  std2::eprintln(2.0f);
  std2::eprintln(-0.5);
  std2::eprintln(4.75L);
// ERR-NEXT:literal
// ERR-NEXT:view
// ERR-EMPTY:
// ERR-NEXT:-42
// ERR-NEXT:42
// ERR-NEXT:-3
// ERR-NEXT:3
// ERR-NEXT:123456789012
// ERR-NEXT:18446744073709551615
// ERR-NEXT:2.000000
// ERR-NEXT:-0.500000
// ERR-NEXT:4.750000
}

// A bool prints as a word, from a variable and from a comparison.
void booleans() safe {
  bool yes = true;
  std2::println(yes);
  std2::println(1 > 2);
  std2::print(false);
  std2::print(" ");
  std2::print(yes);
  std2::println("");
  std2::eprint(yes);
  std2::eprintln(false);
// OUT-NEXT:true
// OUT-NEXT:false
// OUT-NEXT:false true
// ERR-NEXT:truefalse
}

// A number too long for a small buffer still prints whole.
void long_numbers() safe {
  std2::print(1.7976931348623157e308);
  std2::println("");
  std2::eprintln(-1.7976931348623157e308);
// OUT-NEXT:179769313486231570{{[0-9]+}}.000000
// ERR-NEXT:-179769313486231570{{[0-9]+}}.000000
}

int main() safe {
  println_text();
  println_integers();
  println_floats();
  print_all();
  eprint_all();
  eprintln_all();
  booleans();
  long_numbers();
  std2::println("end");
  std2::eprintln("end");
// OUT-NEXT:end
// ERR-NEXT:end
  return 0;
}
