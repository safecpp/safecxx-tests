// std2::format and the formatting forms of print and println: std::format's
// syntax over numbers, bool, characters, std2 strings and views, and types
// that implement display, which take a string's width and alignment. An
// argument may be a borrow, formatted as what it borrows, and a char32_t
// prints as the character.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// RUN: %safecxx -std=c++20 -fno-exceptions %s -lstdc++ -o %t.noexc
// RUN: %t.noexc | FileCheck %s

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;

struct point {
  int x;
  int y;
};

impl point : std2::display {
  void fmt(const self^, std2::string^ out) safe override {
    out.append(std2::format("({}, {})", self->x, self->y).str());
  }
};

int main() safe {
  int n = 42;
  unsigned long big = 18446744073709551615ul;
  double d = 1.5;
  bool yes = true;
  char c = 'x';
  std2::string name("Ada");
  std2::string_view view("view");
  point p{ 3, 4 };

  CHECK(std2::format("{}", n).str() == sv("42"));
  CHECK(std2::format("{} {}", n, big).str() == sv("42 18446744073709551615"));
  CHECK(std2::format("{:>5}|{:<5}|{:^5}|", n, n, n).str() == sv("   42|42   | 42  |"));
  CHECK(std2::format("{:05} {:x} {:#b}", n, n, n).str() == sv("00042 2a 0b101010"));
  CHECK(std2::format("{:.2f} {:e}", d, d).str() == sv("1.50 1.500000e+00"));
  CHECK(std2::format("{} {}", yes, c).str() == sv("true x"));
  CHECK(std2::format("{1} {0} {1}", n, c).str() == sv("x 42 x"));
  CHECK(std2::format("{{}}").str() == sv("{}"));
  CHECK(std2::format("no arguments").str() == sv("no arguments"));

  // std2 strings and views.
  CHECK(std2::format("{} {}", name, view).str() == sv("Ada view"));
  CHECK(std2::format("[{:>6}] [{:*<6}] [{:.2}]", name, view, name).str() ==
        sv("[   Ada] [view**] [Ad]"));
  CHECK(std2::format("{}", sv("h\xc3\xa9")).str() == sv("h\xc3\xa9"));

  // A type that implements display, and one behind a box.
  CHECK(std2::format("{}", p).str() == sv("(3, 4)"));
  CHECK(std2::format("[{:>8}]", p).str() == sv("[  (3, 4)]"));
  std2::box<point> boxed(point{ 1, 2 });
  CHECK(std2::format("{}", boxed).str() == sv("(1, 2)"));

  // A width and a precision taken from arguments, one through a borrow.
  int width = 6;
  const int^ places = ^const width;
  CHECK(std2::format("[{:{}}] [{:.{}f}]", n, width, d, 1).str() == sv("[    42] [1.5]"));
  CHECK(std2::format("[{:>{}}]", p, places).str() == sv("[(3, 4)]"));

  // Borrows format as the value they borrow, with its specification.
  const int^ r = ^const n;
  const int^ const^ rr = ^const r;
  CHECK(std2::format("{} {:x} {:>4}", r, r, rr).str() == sv("42 2a   42"));
  const point^ pr = ^const p;
  CHECK(std2::format("{:<8}|", pr).str() == sv("(3, 4)  |"));

  // char32_t prints as the character in UTF-8, and a value that isn't a
  // Unicode scalar value as U+FFFD.
  char32_t e = U'\u00e9';
  char32_t surrogate = char32_t(0xD800);
  CHECK(std2::format("{}{}", e, U'!').str() == sv("\xc3\xa9!"));
  CHECK(std2::format("[{:>3}]", e).str() == sv("[  \xc3\xa9]"));
  CHECK(std2::format("{}", surrogate).str() == sv("\xef\xbf\xbd"));

  // The arguments are only borrowed.
  std2::string again = std2::format("{}{}", name, name);
  CHECK(again.str() == sv("AdaAda"));
  CHECK(name.str() == sv("Ada"));

  // CHECK: Ada is 42
  std2::println("{} is {}", name, n);
  // CHECK-NEXT: a=1 b=2
  std2::print("a={} ", 1);
  std2::print("b={}\n", 2);
  // CHECK-NEXT: plain text
  std2::println("plain text");
  std2::eprintln("to {}", sv("stderr"));
  CHECK_EQ(unit::live(), 0);
  return 0;
}
