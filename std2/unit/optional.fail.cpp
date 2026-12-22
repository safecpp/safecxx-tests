// std2::optional and std2::expected: the members that take a callable are
// safe functions, so a callable that is not safe is rejected, by a
// constraint (take_if) or when the member's body calls it (the rest).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

std2::optional<int> some() safe { return .some(1); }
std2::expected<int, long> ok() safe { return .ok(1); }

// Ordinary functions, not marked safe.
int plain(int v) { return v; }
bool plain_test(int v) { return true; }
std2::optional<int> plain_optional(int v) { return .some(v); }
std2::optional<int> plain_make() { return .none; }
std2::expected<int, long> plain_expected(int v) { return .ok(v); }
long plain_error(long e) { return e; }

void optional_map() safe { auto r = some().map(plain); } // expected-note {{in instantiation of function template specialization 'std2::optional<int>::map<int (*)(int)>' requested here}}
void optional_and_then() safe { auto r = some().and_then(plain_optional); } // expected-note {{in instantiation of function template specialization 'std2::optional<int>::and_then<std2::optional<int> (*)(int)>' requested here}}
void optional_filter() safe { auto r = some().filter(plain_test); } // expected-note {{in instantiation of function template specialization 'std2::optional<int>::filter<bool (*)(int)>' requested here}}
void optional_or_else() safe { auto r = some().or_else(plain_make); } // expected-note {{in instantiation of function template specialization 'std2::optional<int>::or_else<std2::optional<int> (*)()>' requested here}}
void optional_map_lambda() safe { auto r = some().map([](int v) { return v; }); } // expected-note {{in instantiation of function template specialization 'std2::optional<int>::map<}}

void optional_take_if() safe {
  std2::optional<int> o = some();
  auto r = mut o.take_if([](int^ v) { return true; }); // expected-error {{no matching member function for call to 'take_if'}}
}

void expected_map() safe { auto r = ok().map(plain); } // expected-note {{in instantiation of function template specialization 'std2::expected<int, long>::map<int (*)(int)>' requested here}}
void expected_map_err() safe { auto r = ok().map_err(plain_error); } // expected-note {{in instantiation of function template specialization 'std2::expected<int, long>::map_err<long (*)(long)>' requested here}}
void expected_and_then() safe { auto r = ok().and_then(plain_expected); } // expected-note {{in instantiation of function template specialization 'std2::expected<int, long>::and_then<std2::expected<int, long> (*)(int)>' requested here}}

// The same callables marked safe are accepted.
int safe_fn(int v) safe { return v; }
void fine() safe {
  auto a = some().map(safe_fn);
  auto b = some().map([](int v) safe { return v; });
  auto c = ok().map(safe_fn);
}

// Diagnostics reported inside the header, at any line of it.
// expected-error@std2/core.h:* 1 {{calling 'operator()', which is not 'safe', is unsafe in a safe context}}
// expected-error@std2/core.h:* 7 {{calling a function that is not 'safe' is unsafe in a safe context}}
// expected-note@std2/core.h:* 1 {{because 'FnMut<}}
// expected-note@std2/core.h:* 1 {{because 'safe(mut f(^args))' evaluated to false}}
// expected-note@std2/core.h:* 1 {{candidate template ignored: constraints not satisfied [with P =}}
// expected-note@std2/core.h:* 8 {{put 'unsafe' before the match arm's expression}}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@25 {{the lambda is declared here without 'safe'}}
