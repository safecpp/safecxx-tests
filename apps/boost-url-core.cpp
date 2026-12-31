// The Boost.URL port (apps/boost-url): the safe core behind its address
// parsers and percent-encoding. The core needs nothing from Boost, so this
// calls it directly: that it parses, prints, decodes and encodes, that a
// buffer that is too small stops the work instead of being overrun, and
// that the whole core is safe. The port's own check is Boost.URL's unit
// tests and a comparison with the original, which are too slow to run here.
// REQUIRES: safecxx, app-boost-url
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -O1 -I %apps/boost-url/include %s -lstdc++ -o %t/core
// RUN: %t/core | FileCheck %s
// RUN: not --crash %t/core overrun 2>&1 | FileCheck --check-prefix=PANIC %s
// RUN: %safecxx -std=c++20 -Xclang -fsafecxx-port-report=%t/core.json -fsyntax-only -I %apps/boost-url/include %s
// RUN: FileCheck --check-prefix=REPORT %s < %t/core.json

// CHECK: ipv4 0 7 1.2.3.4
// CHECK-NEXT: ipv4 5 4
// CHECK-NEXT: ipv6 0 14 ::ffff:1.2.3.4
// CHECK-NEXT: ipv6 0 6 1::2:3
// CHECK-NEXT: ipv6 5
// CHECK-NEXT: pct 0 3
// CHECK-NEXT: pct 1
// CHECK-NEXT: pct 2
// CHECK-NEXT: decode 3 a b
// CHECK-NEXT: decode 2 a
// CHECK-NEXT: view 1 1 1 4 0
// CHECK-NEXT: encode 7 a+b%2Bc
// CHECK-NEXT: encode 9 a%20b%2bc
// CHECK-NEXT: encode 4 a%20

// PANIC: print_octet
// PANIC-NEXT: subscript is out-of-range

// REPORT: "name": "boost::urls::safe_core::parse_ipv6"
// REPORT: "safe": true
// REPORT: "unsafe_blocks": 0

#feature on safety
#include <boost/url/detail/safe_core.hpp>
#include <cstdio>
#include <cstring>

namespace core = boost::urls::safe_core;

struct lower_alpha {
  bool operator()(char c) const noexcept { return c >= 'a' && c <= 'z'; }
};

// The text of a string literal as a slice.
static auto text/(a)(const char* s) -> const core::bytes^/a {
  return std2::slice_from_raw_parts(s, std::strlen(s));
}

static void show(const core::bytes^ s, std::size_t n) {
  for (std::size_t i = 0; i < n; ++i) std::putchar(s[i]);
  std::putchar('\n');
}

int main(int argc, char** argv) {
  if (argc > 1) {
    // Fifteen characters don't fit in four: the write is refused.
    [unsigned char; 4] a{255, 255, 255, 255};
    [char; 4] small{};
    core::print_ipv4(^const a, ^small, 0);
    return 0;
  }
  [char; 64] buf{};
  {
    std::size_t pos = 0;
    [unsigned char; 4] a{};
    core::status st = core::parse_ipv4(text("1.2.3.4"), ^pos, ^a);
    std::size_t n = core::print_ipv4(^const a, ^buf, 0);
    std::printf("ipv4 %d %zu ", static_cast<int>(st), pos);
    show(^const buf, n);
    pos = 0;
    st = core::parse_ipv4(text("1.256.3.4"), ^pos, ^a);
    std::printf("ipv4 %d %zu\n", static_cast<int>(st), pos);
  }
  {
    std::size_t pos = 0;
    [unsigned char; 16] a{};
    core::status st = core::parse_ipv6(text("::ffff:1.2.3.4"), ^pos, ^a);
    std::size_t n = core::print_ipv6(^const a, ^buf, 0);
    std::printf("ipv6 %d %zu ", static_cast<int>(st), pos);
    show(^const buf, n);
    pos = 0;
    st = core::parse_ipv6(text("1:0:0:0:0:0:2:3"), ^pos, ^a);
    n = core::print_ipv6(^const a, ^buf, 0);
    std::printf("ipv6 %d %zu ", static_cast<int>(st), n);
    show(^const buf, n);
    pos = 0;
    st = core::parse_ipv6(text("1::2::3"), ^pos, ^a);
    std::printf("ipv6 %d\n", static_cast<int>(st));
  }
  {
    std::size_t dn = 0;
    core::pct_status st = core::validate_pct(text("a%20b"), ^dn);
    std::printf("pct %d %zu\n", static_cast<int>(st), dn);
    std::printf("pct %d\n", static_cast<int>(core::validate_pct(text("a%2xb"), ^dn)));
    std::printf("pct %d\n", static_cast<int>(core::validate_pct(text("a%2"), ^dn)));
    std::size_t n = core::decode(^buf, text("a%20b"), false);
    std::printf("decode %zu ", n);
    show(^const buf, n);
    // A buffer of two takes two of the three bytes.
    [char; 2] two{};
    n = core::decode(^two, text("a%20b"), false);
    std::printf("decode %zu %c\n", n, two[0]);
  }
  {
    const core::bytes^ s = text("a%20b+c");
    std::printf("view %d %d %d %zu %d\n",
        static_cast<int>(core::decoded_starts_with(s, 5, true, text("a b"))),
        static_cast<int>(core::decoded_ends_with(s, 5, true, text("b c"))),
        static_cast<int>(core::decoded_at(s, 1, true) == ' '),
        core::decoded_find(s, true, 'b'),
        core::decoded_compare(s, 5, true, text("a b c")));
  }
  {
    lower_alpha set;
    // A space as '+', which makes a '+' in the text an escape.
    std::size_t n = core::encode(^buf, text("a b+c"), ^const set, true, false);
    std::printf("encode %zu ", n);
    show(^const buf, n);
    // A space as an escape, with lower-case digits.
    n = core::encode(^buf, text("a b+c"), ^const set, false, true);
    std::printf("encode %zu ", n);
    show(^const buf, n);
    // Four characters of room: "a" and one whole escape, and no more.
    [char; 4] four{};
    n = core::encode(^four, text("a b c"), ^const set, false, false);
    std::printf("encode %zu ", n);
    show(^const four, n);
  }
  return 0;
}
