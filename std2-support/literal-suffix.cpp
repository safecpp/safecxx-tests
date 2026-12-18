// Literal suffixes without a leading '_', as std2.h declares them
// ('operator""sv2'). Under safety any identifier after a string literal is
// its ud-suffix and declaring such an operator is not diagnosed; legacy code
// keeps the reserved-suffix error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=legacy -DLEGACY %s

#ifndef LEGACY
#feature on safety
// expected-no-diagnostics
#endif

using size_t = decltype(sizeof(0));

struct view { const void* p; size_t n; int width; };

constexpr view operator""sv2(const char* p, size_t n) noexcept { return { p, n, 1 }; }
// legacy-error@-1 {{invalid suffix on literal; C++11 requires a space between literal and identifier}}
// legacy-warning@-2 {{user-defined literal suffixes not starting with '_' are reserved}}
constexpr view operator""sv2(const char8_t* p, size_t n) noexcept { return { p, n, 8 }; }
// legacy-error@-1 {{invalid suffix on literal; C++11 requires a space between literal and identifier}}
// legacy-warning@-2 {{user-defined literal suffixes not starting with '_' are reserved}}
constexpr view operator""sv2(const char16_t* p, size_t n) noexcept { return { p, n, 16 }; }
// legacy-error@-1 {{invalid suffix on literal; C++11 requires a space between literal and identifier}}
// legacy-warning@-2 {{user-defined literal suffixes not starting with '_' are reserved}}
constexpr view operator""sv2(const char32_t* p, size_t n) noexcept { return { p, n, 32 }; }
// legacy-error@-1 {{invalid suffix on literal; C++11 requires a space between literal and identifier}}
// legacy-warning@-2 {{user-defined literal suffixes not starting with '_' are reserved}}

#ifndef LEGACY
int f() {
  view a = "hello, world!"sv2;
  view b = u8"hello"sv2;
  view c = u"hello"sv2;
  view d = U"hello"sv2;
  return a.width + b.width + c.width + d.width + (int)a.n;
}
static_assert(("abc"sv2).n == 3);
static_assert((U"ab"sv2).width == 32);
#else
// Legacy code keeps treating the identifier as a separate token.
#define SFX "x"
const char* g = "a"SFX; // legacy-error {{invalid suffix on literal; C++11 requires a space between literal and identifier}}
#endif
