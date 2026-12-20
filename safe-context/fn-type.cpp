// "safe" is part of the function type, like noexcept, and is written after
// the noexcept-specifier. A safe function pointer converts to an unsafe one
// but not the reverse.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

#include <type_traits>

using F1 = void(int);
using F2 = void(int) safe;
using F3 = void(int) noexcept;
using F4 = void(int) noexcept safe;

static_assert(!std::is_same_v<F1, F2>);
static_assert(!std::is_same_v<F3, F4>);

static_assert(std::is_convertible_v<F2*, F1*>);
static_assert(std::is_convertible_v<F4*, F3*>);
static_assert(std::is_convertible_v<F4*, F1*>);
static_assert(!std::is_convertible_v<F1*, F2*>);
static_assert(!std::is_convertible_v<F3*, F4*>);

void s(int) safe;
void u(int);

F1* to_plain = &s;
F2* to_safe = &u;                // expected-error-re {{{{.*}}cannot initialize{{.*}}}}
// const, because naming a mutable global is unsafe in a safe context.
F2* const ok_safe = &s;

void wrong_order() safe noexcept; // expected-error-re {{{{.*}}}}

// The draft does not spell out redeclaration rules; this follows noexcept,
// where a mismatched redeclaration is an error.
void redecl() safe;              // expected-note-re {{{{.*}}previous{{.*}}}}
void redecl() { }                // expected-error-re {{{{.*}}safe{{.*}}}}

void call_through_pointer() safe {
  ok_safe(1);
}
