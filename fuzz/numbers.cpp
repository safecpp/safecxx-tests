// Differential fuzz driver: std2::parse and std2::to_string for numbers.
// Generated text, valid or nearly so, is compared with a grammar written out
// here, strtof and strtod, and 128-bit arithmetic; random bit patterns must
// come back from their text.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t 6000 | FileCheck %s
// CHECK: fuzz ok: 6000 inputs

#include "Inputs/fuzz.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <string>

#feature on safety
#include <std2.h>

using std2::parse_error;

static bool is_digit(char c) { return c >= '0' && c <= '9'; }

static std2::string copy_of(const std::string& s) {
  return std2::string(std2::string_view(std2::slice_from_raw_parts(s.data(), s.size())));
}

static bool same_word(const char* s, const char* word) {
  return strcasecmp(s, word) == 0;
}

// Whether s is a floating-point number as Rust reads it.
static bool is_float(const std::string& s) {
  const char* p = s.c_str();
  if (*p == '+' || *p == '-') ++p;
  if (same_word(p, "inf") || same_word(p, "infinity") || same_word(p, "nan"))
    return s.size() == std::strlen(s.c_str());
  int digits = 0;
  for (; is_digit(*p); ++p) ++digits;
  if (*p == '.')
    for (++p; is_digit(*p); ++p) ++digits;
  if (digits == 0) return false;
  if (*p == 'e' || *p == 'E') {
    ++p;
    if (*p == '+' || *p == '-') ++p;
    if (!is_digit(*p)) return false;
    while (is_digit(*p)) ++p;
  }
  return p == s.c_str() + s.size();
}

template<class T>
static bool same_value(T a, T b) {
  if (std::isnan(a) || std::isnan(b)) return std::isnan(a) && std::isnan(b);
  return a == b && std::signbit(a) == std::signbit(b);
}

template<class T>
static T read(const char* s) {
  if constexpr (__is_same(T, float)) return std::strtof(s, nullptr);
  else return std::strtod(s, nullptr);
}

template<class T>
static void parse_float(const std::string& s) {
  std2::string text = copy_of(s);
  match (std2::parse<T>(text.str())) -> void {
    .ok(x) => {
      FUZZ_CHECK(is_float(s));
      FUZZ_CHECK(same_value(x, read<T>(s.c_str())));
    }
    .err(e) => {
      FUZZ_CHECK(!is_float(s));
      FUZZ_CHECK((e == parse_error::empty) == s.empty());
      FUZZ_CHECK(e != parse_error::overflow);
    }
  };
}

// Digits, a point, an exponent and signs, mostly in that order.
static std::string float_text(FuzzInput& in) {
  static const char any[] = "0123456789+-.eE infaty(x\0";
  std::string s;
  unsigned kind = mut in.byte();
  if (kind % 4 == 0) s = kind & 4 ? "-" : "+";
  if (kind % 32 == 1) {
    const char* words[] = {"inf", "INFINITY", "nan", "infinit", "nan(1)", "Inf"};
    mut s += words[mut in.byte() % 6];
  } else {
    // Long runs of zeros put the value in range only with the exponent.
    unsigned long zeros = kind & 64 ? mut in.below(400) : 0;
    for (unsigned i = mut in.byte() % 8; i; --i) mut s += char('0' + mut in.byte() % 10);
    if (kind & 8) mut s.append(zeros, '0');
    if (kind & 16) {
      mut s += '.';
      if (!(kind & 8)) mut s.append(zeros, '0');
      for (unsigned i = mut in.byte() % 20; i; --i) mut s += char('0' + mut in.byte() % 10);
    }
    if (kind & 32) {
      mut s += kind & 128 ? "e-" : "e";
      mut s += std::to_string(mut in.below(kind % 3 ? 800 : 50));
    }
  }
  if (mut in.byte() % 4 == 0) {
    std::size_t at = mut in.below(s.size() + 1);
    mut s.insert(at, 1, any[mut in.byte() % (sizeof any - 1)]);
  }
  return s;
}

template<class T, class Bits>
static void float_back(FuzzInput& in) {
  Bits bits = 0;
  for (std::size_t i = 0; i < sizeof(T); ++i) bits = bits << 8 | mut in.byte();
  T x;
  std::memcpy(&x, &bits, sizeof x);
  std2::string text = std2::to_string(x);
  FUZZ_CHECK(same_value(std2::parse<T>(text.str()).or_panic(), x));
  if (!std::isfinite(x)) return;
  std::string s(text.data(), text.size());
  FUZZ_CHECK(s.find_first_of("eE") == std::string::npos);
  FUZZ_CHECK(same_value(read<T>(s.c_str()), x));
  // No more digits than the shortest %g form that reads back.
  std::size_t digits = 0, last = 0;
  bool started = false;
  for (char c : s) {
    if (!is_digit(c)) continue;
    if (c != '0') started = true;
    if (started) ++digits;
    if (c != '0') last = digits;
  }
  char buf[64];
  std::size_t shortest = 1;
  for (; shortest < 18; ++shortest) {
    std::snprintf(buf, sizeof buf, "%.*e", static_cast<int>(shortest - 1), static_cast<double>(x));
    if (read<T>(buf) == x) break;
  }
  FUZZ_CHECK(last <= shortest);
}

static int digit_value(char c) {
  if (is_digit(c)) return c - '0';
  if (c >= 'a' && c <= 'z') return c - 'a' + 10;
  if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
  return 99;
}

// The outcome of parsing s, from arithmetic in which T's range is small.
template<class T>
static void parse_int(FuzzInput& in, bool with_base) {
  int base = with_base ? 2 + static_cast<int>(mut in.byte() % 35) : 10;
  static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ+- .x";
  std::string s;
  unsigned sign = mut in.byte();
  if (sign % 3 == 1) mut s += '-';
  if (sign % 3 == 2) mut s += '+';
  for (std::size_t i = mut in.below(sign & 64 ? 70 : 12); i; --i) {
    unsigned pick = mut in.byte();
    mut s += pick >= 250 ? digits[pick % (sizeof digits - 1)] : digits[pick % base];
  }

  const char* p = s.c_str();
  bool minus = *p == '-';
  if (minus || *p == '+') ++p;
  bool valid = *p != 0 && !(minus && !std::is_signed_v<T>);
  bool fits = true;
  __int128 value = 0;
  for (; *p && valid; ++p) {
    int d = digit_value(*p);
    if (d >= base) valid = false;
    if (fits) value = value * base + (minus ? -d : d);
    if (value > std::numeric_limits<T>::max() || value < std::numeric_limits<T>::min()) fits = false;
  }
  std2::string text = copy_of(s);
  match (with_base ? std2::parse<T>(text.str(), base) : std2::parse<T>(text.str())) -> void {
    .ok(x) => {
      FUZZ_CHECK(valid && fits && x == value);
      if (!with_base) FUZZ_CHECK(std2::parse<T>(std2::to_string(x).str()).or_panic() == x);
      if (!with_base) FUZZ_CHECK(std2::to_string(x) == copy_of(std::to_string(x)));
    }
    .err(e) => {
      if (s.empty()) FUZZ_CHECK(e == parse_error::empty);
      else if (!valid) FUZZ_CHECK(e == parse_error::invalid);
      else FUZZ_CHECK(!fits && e == parse_error::overflow);
    }
  };
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  FuzzInput in(data, size);
  while (!in.done()) {
    unsigned op = mut in.byte();
    bool base = op & 128;
    switch (op % 12) {
    case 0: parse_int<signed char>(mut in, base); break;
    case 1: parse_int<unsigned char>(mut in, base); break;
    case 2: parse_int<short>(mut in, base); break;
    case 3: parse_int<unsigned>(mut in, base); break;
    case 4: parse_int<long long>(mut in, base); break;
    case 5: parse_int<unsigned long long>(mut in, base); break;
    case 6: float_back<float, std::uint32_t>(mut in); break;
    case 7: float_back<double, std::uint64_t>(mut in); break;
    default: {
      std::string s = float_text(mut in);
      parse_float<float>(s);
      parse_float<double>(s);
    }
    }
  }
  return 0;
}
