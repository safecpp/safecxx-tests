// The examples of spec/std2-guide/format.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t 2>%t.err | FileCheck %s
// RUN: FileCheck %s --check-prefix=ERR < %t.err

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: format
void format_example() safe {
  string name("Ada");
  double ratio = 0.5;
  assert(format("{} is {:.2f}", name, ratio) == "Ada is 0.50");
  assert(format("{:>5}|{:<5}|{:^5}", 42, 42, 42) == "   42|42   | 42  ");
  assert(format("{:#x} {:05}", 255, 42) == "0xff 00042");
  assert(format("{1}{0}{1}", 'a', 'b') == "bab");
  assert(format("{{}}") == "{}");
}

// example: Width from an argument
void width_example() safe {
  int width = 6;
  assert(format("[{:{}}]", 42, width) == "[    42]");
  assert(format("[{:.{}f}]", 1.25, 1) == "[1.2]");
}

// example: Borrows and containers
void arguments_example() safe {
  int n = 255;
  const int^ borrowed = ^const n;
  assert(format("{:x}", borrowed) == "ff");
  vector<int> v = {1, 2};
  assert(format("{:>8}", v) == "  [1, 2]");
}

// example: Your own types setup
struct point {
  int x;
  int y;
};

impl point : display {
  void fmt(const self^, string^ out) safe override {
    mut out->append(format("({}, {})", self->x, self->y).str());
  }
};

// example: Your own types
void own_type_example() safe {
  point p{3, 4};
  assert(format("{}", p) == "(3, 4)");
  assert(format("[{:>8}]", p) == "[  (3, 4)]");
}

// example: print
void print_example() safe {
  print("{} of ", 1);
  print("{}\n", 3);  // the line is "1 of 3"
}

// example: println
void println_example() safe {
  string name("Ada");
  println("{}: {:.1f}", name, 9.75);  // prints "Ada: 9.8"
  println("{}");                      // no arguments: prints "{}"
}

// example: eprint
void eprint_example() safe {
  eprint("{}% ", 50);
  eprint("{}%\n", 100);  // the line is "50% 100%"
}

// example: eprintln
void eprintln_example() safe {
  eprintln("can't open {}", string_view("a.txt"));
}

// example: format_string setup
template<class T>
string labelled(string_view label, format_string<std::type_identity_t<T>> fmt,
                const T^ value) safe {
  string out(label);
  mut out.append(format<T>(fmt, value).str());
  return rel out;
}

// example: format_string
void format_string_example() safe {
  assert(labelled("size: ", "{:>4}", 12) == "size:   12");
}

// example: data
void data_example() safe {
  format_string<int> fmt("{:x}");
  const char* p = fmt.data();
  unsafe { assert(p[2] == 'x'); }
}

// example: size
void size_example() safe {
  format_string<int> fmt("{:x}");
  assert(fmt.size() == 4);
}

// example: std::formatter
void formatter_example() {
  string name("Ada");
  std::string text = std::format("[{:>5}]", name);
  assert(text == "[  Ada]");
}
// end

// CHECK: {{^}}1 of 3{{$}}
// CHECK-NEXT: {{^}}Ada: 9.8{{$}}
// CHECK-NEXT: {{^}}{}{{$}}
// ERR: {{^}}50% 100%{{$}}
// ERR-NEXT: {{^}}can't open a.txt{{$}}

// example: try_format
void try_format_example() safe {
  string name("Ada");
  match (try_format("{} is {}", name, 36)) {
    .some(text) => assert(text == "Ada is 36");
    .none       => assert(name == "Ada");  // no memory: nothing was made
  };
  assert(try_format("{:{}}", 7, -1).is_none());  // a negative width
}
// end

int main() {
  try_format_example();
  format_example(); width_example(); arguments_example(); own_type_example();
  print_example(); println_example(); eprint_example(); eprintln_example();
  format_string_example(); data_example(); size_example(); formatter_example();
}
