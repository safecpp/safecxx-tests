// The examples of spec/std2-guide/interop.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; a section named 'setup' is shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: from_std
void from_std_example() safe {
  unsafe {
    std::string good("caf\u00e9");
    std::string bad("\xff");
  }
  string text = from_std(^const good).or_panic();
  assert(text == "caf\u00e9");
  assert(from_std(^const bad).is_none());
}

// example: from_std of a string_view
void from_std_view_example() safe {
  unsafe {
    std::string_view view = "abc";
    string text = from_std(view).or_panic();  // the literal is always there
  }
  assert(text == "abc");
}

// example: from_std of a vector
void from_std_vector_example() safe {
  unsafe { std::vector<int> old = {1, 2, 3}; }
  vector<int> v = from_std(^old);
  assert((v == vector<int>{1, 2, 3}));
  unsafe { assert(old.empty()); }
}

// example: from_std of a span
void from_std_span_example() safe {
  vector<int> v = {1, 2, 3};
  std::span<const int> view = to_std(v.slice());
  unsafe { const [int; dyn]^ s = from_std(view); }  // 'v' is still there
  assert((*s)~length == 3 && s[2] == 3);
}

// example: from_std_lossy
void from_std_lossy_example() safe {
  unsafe { std::string bytes("a\xff" "b"); }
  assert(from_std_lossy(^const bytes) == "a\ufffdb");
}

// example: to_std
void to_std_example() safe {
  string name("Ada");
  unsafe {
    std::string whole = to_std(^const name);
    std::string start = to_std(name.str().substr(0, 2));
    assert(whole == "Ada" && start == "Ad");
  }
}

// example: to_std of a vector
void to_std_vector_example() safe {
  vector<int> v = {1, 2, 3};
  unsafe {
    std::vector<int> old = to_std(rel v);
    assert(old.size() == 3 && old[2] == 3);
  }
}

// example: to_std of a slice
void to_std_slice_example() safe {
  vector<int> v = {1, 2, 3};
  std::span<int> all = to_std(mut v.slice());
  unsafe { all[0] = 10; }
  assert(v[0] == 10);
}

// example: to_std_view
void to_std_view_example() safe {
  string name("Ada");
  std::string_view view = to_std_view(name.str());
  unsafe { assert(view == "Ada"); }  // 'name' is still there
}

// example: println
void println_example() safe {
  unsafe { std::string line("from std"); }
  println(^const line);  // prints "from std"
}
// end

// CHECK: {{^}}from std{{$}}

int main() {
  from_std_example(); from_std_view_example(); from_std_vector_example();
  from_std_span_example(); from_std_lossy_example(); to_std_example();
  to_std_vector_example(); to_std_slice_example(); to_std_view_example();
  println_example();
}
