// The std2 types that a const variable at namespace scope can hold: each of
// these initializers is a constant expression (spec/std2.md 2.8), so that
// safe code can name the variable.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

namespace chrono = std2::chrono;

constinit const std2::string s0{};
constinit const std2::vector<std2::string> s1{};
constinit const std2::deque<int> s2{};
constinit const std2::map<int, std2::string> s3{};
constinit const std2::set<int> s4{};
constinit const std2::unordered_map<int, int> s5{};
constinit const std2::unordered_set<int> s6{};
constinit const std2::stack<int> s7{};
constinit const std2::queue<int> s8{};
constinit const std2::priority_queue<int> s9{};
constinit const std2::string_view s10 = "text";
constinit const std2::u32string_view s11 = U"text";
constinit const std2::pair<int, char> s12(1, 'a');
constinit const std2::atomic<int> s13(1);
constinit const std2::atomic_flag s14{};
constinit const std2::mutex<int> s15(1);
constinit const std2::mutex<std2::map<int, std2::string>> s16{};
constinit const std2::shared_mutex<int> s17(1);
constinit const std2::shared_mutex<std2::string> s18{};
constinit const std2::condition_variable s19{};
constinit const std2::once_flag s20{};
constinit const std2::once_lock<std2::string> s21{};
constinit const std2::lazy_lock<std2::string> s22([]() safe { return std2::string("x"); });
constinit const std2::optional<int> s23 = .some(1);
constinit const std2::optional<std2::string> s24 = .none;
constinit const chrono::duration s25 = chrono::seconds(2) + chrono::milliseconds(5) * 3;
constinit const bool s26 = chrono::hours(1) > chrono::minutes(59);
constinit const chrono::duration s27{};
constinit thread_local const std2::cell<int> t0(1);
constinit thread_local const std2::local_key<std2::string> t1([]() safe { return std2::string("x"); });

constexpr chrono::duration too_long = chrono::hours(1) * 0x7fffffffffff; // expected-error {{must be initialized by a constant expression}}

int name_them() safe {
  return (int)(s0.size() + s1.size() + s2.size() + s3.size() + s4.size() + s5.size() +
               s6.size() + s7.size() + s8.size() + s9.size() + s10.size() + s11.size()) +
         s12.first + s13.load() + *s15.lock() + *s17.lock_shared() +
         (s20.done() || s21.get().is_some() || s23.is_some() || s24.is_some() ? 1 : 0) +
         (int)s22.get()->size() + (int)s25.count() + (s26 ? 1 : 0) + (int)s27.count() + t0.get() +
         t1.with([](const std2::string^ s) safe { return (int)s->size(); });
}

// A class that checks for use after its destructor has run says so.
struct [[unsafe::usable_after_destruction]] checked {
  int n = 0;
  constexpr checked() safe { }
  ~checked() safe { }
};
struct unchecked { int n = 0; constexpr unchecked() safe { } ~unchecked() safe { } };
thread_local const checked yes{};
thread_local const unchecked no{};
int after() safe { return yes.n + no.n; } // expected-error {{naming 'no' is unsafe in a safe context: it is destroyed when its thread ends}}
int bad [[unsafe::usable_after_destruction]]; // expected-warning {{attribute only applies to classes}}
