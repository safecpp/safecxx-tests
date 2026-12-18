// AddressSanitizer works on Safe C++: std2's unsafe internals (vector
// shifting and growth, map insertion and replacement, string building,
// box/rc/arc allocation, relocation out of containers) run clean, and the
// bugs unsafe code can still write are reported: a raw read past
// the end of a vector and a read through a pointer whose box is gone.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address -fno-omit-frame-pointer %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t | FileCheck %s --check-prefix=CLEAN
// RUN: not %t overflow 2>&1 | FileCheck %s --check-prefix=OVERFLOW
// RUN: not %t after-free 2>&1 | FileCheck %s --check-prefix=AFTER-FREE

#include <cstring>

#feature on safety
#include <std2.h>

int exercise() safe {
  std2::vector<std2::string> v{};
  for (int i = 0; i < 100; ++i)
    mut v.push_back(std2::to_string(i));
  for (int i = 0; i < 50; ++i)
    mut v.insert(0, std2::to_string(-i));
  for (int i = 0; i < 40; ++i)
    std2::string s = mut v.remove(10);
  std2::vector<std2::string> copy = cpy v;
  mut v.clear();

  std2::map<std2::string, std2::vector<int>> m{};
  for (int i = 0; i < 200; ++i) {
    std2::vector<int> values{};
    mut values.push_back(i);
    mut m.insert(std2::to_string(i % 37), rel values);
  }
  std2::map<std2::string, std2::vector<int>> m2 = cpy m;
  std2::string key("5");
  std2::optional<std2::vector<int>> gone = mut m2.remove(key);

  std2::string text{};
  for (int i = 0; i < 1000; ++i)
    mut text.push(U'€');

  std2::box<std2::string> b(std2::string("boxed"));
  std2::box<std2::string> b2 = cpy b;
  std2::rc<int> r(1);
  std2::arc<int> a(2);
  return (int)(copy.size() + m.size() + m2.size() + text.size());
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  if (std::strcmp(mode, "overflow") == 0) {
    std2::vector<int> v{};
    mut v.push_back(1);
    const int* p = v.data();
    return p[1];
  }
  if (std::strcmp(mode, "after-free") == 0) {
    int* p;
    {
      std2::box<int> b(7);
      p = b.get();
    }
    return *p;
  }
  printf("total %d\n", exercise());
  return 0;
}
// CLEAN: total 3183
// OVERFLOW: ERROR: AddressSanitizer: heap-buffer-overflow
// AFTER-FREE: ERROR: AddressSanitizer: heap-use-after-free
