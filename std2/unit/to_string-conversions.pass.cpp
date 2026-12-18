// std2::to_string(bool) is chosen only for bool. A character, a string
// literal or a pointer converts to bool implicitly, and printing "true" for
// them is never what the caller meant, so those calls do not compile.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only %s

#include <std2.h>

template<class T>
concept has_to_string = requires(T value) { std2::to_string(value); };

static_assert(has_to_string<bool>);
static_assert(has_to_string<int>);
static_assert(has_to_string<double>);

static_assert(!has_to_string<char>);
static_assert(!has_to_string<const char*>);
static_assert(!has_to_string<int*>);
static_assert(!has_to_string<void*>);
static_assert(!has_to_string<std::nullptr_t>);
