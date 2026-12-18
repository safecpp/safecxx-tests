// std2::source_location, and the small pieces beside panic: is_clone,
// allocated_or_panic and allocate_array when they succeed.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include <cstring>

#include "Inputs/check.h"

#feature on safety

// The location of the call, as a default argument captures it.
std2::source_location here(std2::source_location loc = std2::source_location::current()) safe {
  return loc;
}

bool ends_with(const char* text, const char* suffix) {
  std::size_t n = std::strlen(text);
  std::size_t m = std::strlen(suffix);
  return n >= m && std::strcmp(text + n - m, suffix) == 0;
}

void current() safe {
  std2::source_location a = std2::source_location::current(); int line_a = __LINE__;
  CHECK_EQ(a.line(), static_cast<uint32_t>(line_a));
  CHECK(a.column() > 0u);
  unsafe { CHECK(ends_with(a.file_name(), "source_location.pass.cpp")); }
  unsafe { CHECK(std::strcmp(a.function_name(), "current") == 0); }
}

void as_default_argument() safe {
  std2::source_location a = here(); int line_a = __LINE__;
  std2::source_location b = here(); int line_b = __LINE__;
  CHECK_EQ(a.line(), static_cast<uint32_t>(line_a));
  CHECK_EQ(b.line(), static_cast<uint32_t>(line_b));
  CHECK(a.line() != b.line());
  // The caller's function, not the one that declares the default argument.
  unsafe { CHECK(std::strcmp(a.function_name(), "as_default_argument") == 0); }
  unsafe { CHECK(ends_with(b.file_name(), "source_location.pass.cpp")); }
}

void given_values() safe {
  std2::source_location loc = std2::source_location::current("file.cpp", "fn", 12, 34);
  CHECK_EQ(loc.line(), 12u);
  CHECK_EQ(loc.column(), 34u);
  unsafe { CHECK(std::strcmp(loc.file_name(), "file.cpp") == 0); }
  unsafe { CHECK(std::strcmp(loc.function_name(), "fn") == 0); }
  std2::source_location copy = loc;
  CHECK_EQ(copy.line(), 12u);
}

// Usable in constant expressions.
constexpr std2::source_location fixed = std2::source_location::current("f", "g", 1, 2);
static_assert(fixed.line() == 1);
static_assert(fixed.column() == 2);

// is_clone: what the container copies of std2 may copy.
struct plain { int x; };
static_assert(std2::is_clone_v<int>);
static_assert(std2::is_clone_v<plain>);
static_assert(std2::is_clone_v<std2::string>);
static_assert(std2::is_clone_v<const int^>);
static_assert(!std2::is_clone_v<int^>);
static_assert(std2::is_clone_v<const std2::string^>);
static_assert(!std2::is_clone_v<std2::string^>);
static_assert(std2::is_clone<int>::value);
static_assert(!std2::is_clone<plain^>::value);

void allocated_or_panic() safe {
  int x = 5;
  unsafe { int* p = &x; }
  // A pointer that isn't null comes back unchanged.
  unsafe { CHECK(std2::allocated_or_panic(p) == p); }
  unsafe { CHECK_EQ(*std2::allocated_or_panic(p), 5); }
}

void allocate_array() safe {
  unsafe {
    void* p = std2::allocate_array(16, sizeof(int));
    CHECK(p != nullptr);
    int* ints = static_cast<int*>(p);
    for (int i = 0; i < 16; ++i) ints[i] = i;
    CHECK_EQ(ints[15], 15);
    ::operator delete(p);
    // No elements is still a valid, distinct allocation to free.
    void* none = std2::allocate_array(0, sizeof(int));
    CHECK(none != nullptr);
    ::operator delete(none);
    void* zero_size = std2::allocate_array(8, 0);
    CHECK(zero_size != nullptr);
    ::operator delete(zero_size);
  }
}

int main() safe {
  current();
  as_default_argument();
  given_values();
  allocated_or_panic();
  allocate_array();
  return 0;
}
