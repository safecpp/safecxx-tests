// Shared by the std2 unit tests: CHECK, and an element type that counts its
// live objects.
//
// A unit test is a program that returns 0 when every CHECK holds. A failed
// CHECK prints its condition and location and aborts, so lit reports the
// test and the line.
#ifndef SAFECXX_TEST_STD2_UNIT_CHECK_H
#define SAFECXX_TEST_STD2_UNIT_CHECK_H

#feature on safety
#include <std2.h>

namespace unit {

[[noreturn]] inline void check_failed(std2::string_view condition,
                                      std2::string_view file, int line) noexcept safe {
  unsafe {
    fprintf(stderr, "CHECK failed: %.*s (%.*s:%d)\n", (int)condition.size(),
            condition.data(), (int)file.size(), file.data(), line);
    fflush(stderr);
    abort();
  }
}

// How many `counted` objects exist, and how many copies have been made.
inline const std2::atomic<int> live_objects(0);
inline const std2::atomic<int> copies_made(0);

inline int live() noexcept safe { return live_objects.load(); }
inline int copies() noexcept safe { return copies_made.load(); }

// An element with a value that owns nothing but is counted: constructing or
// copying one adds to live(), destroying one subtracts. A relocation moves
// the bytes and changes nothing. A container test ends with CHECK(live() ==
// 0), which fails for an element dropped twice (the count goes negative
// first) and for one never dropped.
struct counted {
  int value;

  explicit counted(int v) noexcept safe : value(v) { live_objects.fetch_add(1); }

  counted(counted const^ rhs) noexcept safe : value(rhs->value) {
    live_objects.fetch_add(1);
    copies_made.fetch_add(1);
  }

  ~counted() safe { live_objects.fetch_sub(1); }

  bool operator==(self const^, counted const^ rhs) noexcept safe {
    return self->value == rhs->value;
  }

  bool operator<(self const^, counted const^ rhs) noexcept safe {
    return self->value < rhs->value;
  }
};

} // namespace unit

template<>
struct std2::hash<unit::counted> {
  std::size_t operator()(self, const unit::counted^ c) noexcept safe {
    return std2::hash<int>()(c->value);
  }
};

// Variadic so that a condition may hold commas outside parentheses, as in
// impl<T, I>::f(x).
#define CHECK(...)                                                             \
  do {                                                                         \
    if (!(__VA_ARGS__))                                                        \
      unit::check_failed(#__VA_ARGS__, __FILE__, __LINE__);                    \
  } while (0)

#define CHECK_EQ(a, b) CHECK((a) == (b))

// Runs a test function in a constant expression too. A CHECK that fails
// there calls check_failed, which is not constexpr, so it is a compile error
// at the line of the CHECK. The program still calls the test from main: the
// same source is checked both ways.
#define ALSO_CONSTANT(test)                                                    \
  static_assert([]() safe {                                                    \
    test();                                                                    \
    return true;                                                               \
  }())

#endif // SAFECXX_TEST_STD2_UNIT_CHECK_H
