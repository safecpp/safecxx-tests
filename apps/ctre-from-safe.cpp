// CTRE (apps/ctre) used from a file that turns safety on. The library's
// headers are legacy C++: the feature is per file, so they compile as they
// are, its patterns still match at compile time, and its functions are not
// 'safe', so safe code reaches them only through an unsafe block.
// REQUIRES: safecxx, app-ctre
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -I %S/../../apps/ctre/include %s

#include <ctre.hpp>
#include <string_view>

#feature on safety
#include <std2.h>

constexpr auto date = ctll::fixed_string{"([0-9]{4})-([0-9]{2})-([0-9]{2})"};
constexpr auto word = ctll::fixed_string{"[a-z]+"};

// Matching and captures at compile time, in a file with safety on.
static_assert(ctre::match<date>(std::string_view("2026-12-18")));
static_assert(!ctre::match<date>(std::string_view("2026-12-1")));
static_assert(ctre::match<date>(std::string_view("2026-12-18")).get<2>().to_view() == "12");
static_assert(ctre::search<word>(std::string_view("12 ab 34")).to_view() == "ab");
static_assert(!ctre::search<word>(std::string_view("12 34")));

// A safe wrapper: the text is a std2 view, and the unsafe block is where the
// programmer vouches for the legacy call.
bool is_date(std2::string_view text) safe {
  unsafe {
    std::string_view legacy(text.data(), text.size());
    return static_cast<bool>(ctre::match<date>(legacy));
  }
}

// The year of a date, as a view into the text that was passed in.
std2::optional<std2::string_view> year_of(std2::string_view text) safe {
  unsafe {
    std::string_view legacy(text.data(), text.size());
    auto m = ctre::match<date>(legacy);
    if (!m) return .none;
    std::size_t length = m.get<1>().to_view().size();
  }
  return .some(text.substr(0, length));
}

bool without_unsafe(std2::string_view text) safe {
  std::string_view legacy(text.data(), text.size()); // expected-error {{calling constructor 'basic_string_view', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  return static_cast<bool>(ctre::match<date>(legacy)); // expected-error {{calling 'operator bool', which is not 'safe', is unsafe in a safe context}} expected-error-re {{calling 'operator(){{.*}}', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note-re@ctre/wrapper.hpp:206 {{'operator()<std::{{.*}}string_view{{.*}} &>' is declared here without 'safe'}}
// expected-note@ctre/return_type.hpp:410 {{'operator bool' is declared here without 'safe'}}
