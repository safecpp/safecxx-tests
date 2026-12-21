// Conversions: std2::from<T>::conv and std2::into. A type implements the
// interface once per source type, a class template implements it for a
// dependent source type, the arithmetic types convert only where no value is
// lost, and generic code is constrained by the interface.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using sv = std2::string_view;

struct fahrenheit { double degrees; };
struct celsius { double degrees; };
struct kelvin { double degrees; };

impl celsius : std2::from<fahrenheit>::conv {
  static celsius from(fahrenheit f) safe override {
    return celsius{ (f.degrees - 32.0) * 5.0 / 9.0 };
  }
};
impl celsius : std2::from<kelvin>::conv {
  static celsius from(kelvin k) safe override { return celsius{ k.degrees - 273.0 }; }
};

template<class T>
struct wrapper { T value; };

template<class T>
impl wrapper<T> : std2::from<T>::conv {
  static wrapper<T> from(T value) safe override { return wrapper<T>{ rel value }; }
};

static_assert(impl<celsius, std2::from<fahrenheit>::conv>);
static_assert(impl<celsius, std2::from<kelvin>::conv>);
static_assert(!impl<celsius, std2::from<int>::conv>);
static_assert(!impl<fahrenheit, std2::from<celsius>::conv>);
static_assert(impl<wrapper<int>, std2::from<int>::conv>);
static_assert(!impl<wrapper<int>, std2::from<long>::conv>);
static_assert(impl<long, std2::from<int>::conv>);
static_assert(impl<long, std2::from<unsigned>::conv>);
static_assert(impl<double, std2::from<int>::conv>);
static_assert(impl<double, std2::from<float>::conv>);
static_assert(!impl<int, std2::from<long>::conv>);
static_assert(!impl<unsigned, std2::from<int>::conv>);
static_assert(!impl<int, std2::from<unsigned>::conv>);
static_assert(!impl<float, std2::from<int>::conv>);
static_assert(!impl<int, std2::from<double>::conv>);
static_assert(!impl<int, std2::from<int>::conv>);
static_assert(!impl<bool, std2::from<char>::conv>);
static_assert(impl<std2::string, std2::from<std2::string_view>::conv>);
static_assert(impl<std2::optional<int>, std2::from<int>::conv>);
static_assert(impl<std2::box<std2::string>, std2::from<std2::string>::conv>);

template<class To, class From>
constexpr bool can_into = requires(From x) { std2::into<To>(x); };
static_assert(can_into<long, int> && !can_into<int, long>);
static_assert(can_into<celsius, kelvin> && !can_into<kelvin, celsius>);

// Generic code that accepts anything convertible to a celsius.
template<class T>
requires(impl<celsius, std2::from<T>::template conv>)
bool freezing(T reading) safe {
  return std2::into<celsius>(rel reading).degrees <= 0.0;
}

int main() safe {
  celsius c = std2::into<celsius>(fahrenheit{ 212.0 });
  CHECK(c.degrees == 100.0);
  CHECK(std2::into<celsius>(kelvin{ 273.0 }).degrees == 0.0);
  CHECK(impl<celsius, std2::from<kelvin>::conv>::from(kelvin{ 300.0 }).degrees == 27.0);
  CHECK(freezing(fahrenheit{ 14.0 }));
  CHECK(!freezing(kelvin{ 300.0 }));

  wrapper<int> w = std2::into<wrapper<int>>(7);
  CHECK_EQ(w.value, 7);
  wrapper<std2::string> ws = std2::into<wrapper<std2::string>>(std2::string("moved"));
  CHECK(ws.value.str() == sv("moved"));

  long wide = std2::into<long>(-5);
  CHECK_EQ(wide, -5L);
  long from_unsigned = std2::into<long>(4000000000u);
  CHECK_EQ(from_unsigned, 4000000000L);
  double d = std2::into<double>(3);
  CHECK(d == 3.0);

  std2::string s = std2::into<std2::string>(sv("text"));
  CHECK(s.str() == sv("text"));
  std2::optional<int> o = std2::into<std2::optional<int>>(9);
  CHECK_EQ(o.or_panic(), 9);
  std2::box<std2::string> b = std2::into<std2::box<std2::string>>(std2::string("boxed"));
  CHECK(b->str() == sv("boxed"));
  std2::rc<int> r = std2::into<std2::rc<int>>(4);
  CHECK_EQ(*r, 4);
  std2::arc<int> a = std2::into<std2::arc<int>>(5);
  CHECK_EQ(*a, 5);
  CHECK_EQ(unit::live(), 0);
  return 0;
}
