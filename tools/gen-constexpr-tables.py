#!/usr/bin/env python3
"""Writes test/std2/constexpr-tables.cpp: tables of cases for std2 functions
with an exact specification, each answer worked out here in Python.

Usage: gen-constexpr-tables.py [--seed N] [--count N] [-o FILE]

The cases are checked twice by the test it writes, in a constant expression
and when the program runs, so three things must agree: this script, the
constant evaluator and the compiled code. The functions are the ones where a
wrong answer matters most and is least likely to be noticed by eye:

- whether code units are well-formed UTF-8, UTF-16 and UTF-32, against
  Python's strict decoders, with the categories of a decoder stress test
  for UTF-8 written out in full;
- std2::parse of an integer, against a reading of its rules written here;
- std2::sort, against sorted();
- checked_add, checked_sub and checked_mul on int, against Python's integers.

The cases are the boundary values of each rule, then random ones from the
seed. The file is written again only when this script or the rules change:
run it and commit the result.
"""

import argparse
import os
import random
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_OUT = os.path.join(os.path.dirname(HERE), "std2", "constexpr-tables.cpp")

INT_MIN, INT_MAX = -2**31, 2**31 - 1


def c_bytes(data):
    """A C string literal of the bytes, every one as three octal digits, so
    that no escape runs into the character after it."""
    return '"' + "".join("\\%03o" % b for b in data) + '"'


def utf8_valid(data):
    try:
        data.decode("utf-8", "strict")
        return True
    except UnicodeDecodeError:
        return False


def utf16_valid(units):
    try:
        struct.pack("<%dH" % len(units), *units).decode("utf-16-le", "strict")
        return True
    except UnicodeDecodeError:
        return False


def utf32_valid(units):
    return all(u < 0xD800 or 0xDFFF < u <= 0x10FFFF for u in units)


def utf8_cases(rng, count):
    fixed = [
        b"", b"a", b"\x7f", b"\x80", b"\xbf", b"\xc0\x80", b"\xc1\xbf",
        b"\xc2\x80", b"\xdf\xbf", b"\xc2", b"\xc2\x7f", b"\xc2\xc0",
        b"\xe0\x80\x80", b"\xe0\x9f\xbf", b"\xe0\xa0\x80", b"\xe1\x80\x80",
        b"\xec\xbf\xbf", b"\xed\x9f\xbf", b"\xed\xa0\x80", b"\xed\xbf\xbf",
        b"\xee\x80\x80", b"\xef\xbf\xbf", b"\xe2\x82", b"\xe2\x82\xac",
        b"\xe2\x28\xa1", b"\xe2\x82\x28",
        b"\xf0\x80\x80\x80", b"\xf0\x8f\xbf\xbf", b"\xf0\x90\x80\x80",
        b"\xf1\x80\x80\x80", b"\xf3\xbf\xbf\xbf", b"\xf4\x80\x80\x80",
        b"\xf4\x8f\xbf\xbf", b"\xf4\x90\x80\x80", b"\xf5\x80\x80\x80",
        b"\xf7\xbf\xbf\xbf", b"\xf8\x88\x80\x80\x80", b"\xfc\x84\x80\x80\x80\x80",
        b"\xfe", b"\xff", b"\xf0\x9f\x98", b"\xf0\x9f\x98\x80",
        b"\xf0\x28\x8c\xbc", b"\xf0\x90\x28\xbc", b"\xf0\x28\x8c\x28",
        b"a\xc3\xa9b", b"\xc3\xa9\xc3", b"ab\x00cd", b"\x00",
        "\u00e9\u20ac\U0001f600".encode(), b"\xef\xbb\xbfabc",
    ]
    # The categories of a decoder stress test, each written out in full:
    # every continuation byte alone; every lead byte followed by a space;
    # each length of sequence with its last byte missing; the bytes that
    # never occur; the overlong forms of '/' and of U+0000 at every length;
    # the highest overlong form of each length; the surrogates alone and in
    # pairs; and the first and last code point of each length.
    stress = [bytes([b]) for b in range(0x80, 0xC0)]
    stress += [bytes([b, 0x20]) for b in range(0xC0, 0x100)]
    stress += [b"\xc3", b"\xe2\x82", b"\xf0\x9f\x98", b"\xf8\x88\x80\x80",
               b"\xfc\x84\x80\x80\x80", b"\xdf", b"\xef\xbf", b"\xf7\xbf\xbf",
               b"\xfe", b"\xff", b"\xfe\xfe\xff\xff"]
    stress += [b"\xc0\xaf", b"\xe0\x80\xaf", b"\xf0\x80\x80\xaf",
               b"\xf8\x80\x80\x80\xaf", b"\xfc\x80\x80\x80\x80\xaf",
               b"\xc0\x80", b"\xe0\x80\x80", b"\xf0\x80\x80\x80",
               b"\xf8\x80\x80\x80\x80", b"\xfc\x80\x80\x80\x80\x80",
               b"\xc1\xbf", b"\xe0\x9f\xbf", b"\xf0\x8f\xbf\xbf",
               b"\xf8\x87\xbf\xbf\xbf", b"\xfc\x83\xbf\xbf\xbf\xbf"]
    stress += [b"\xed\xa0\x80", b"\xed\xad\xbf", b"\xed\xae\x80", b"\xed\xaf\xbf",
               b"\xed\xb0\x80", b"\xed\xbe\x80", b"\xed\xbf\xbf",
               b"\xed\xa0\x80\xed\xb0\x80", b"\xed\xaf\xbf\xed\xbf\xbf"]
    stress += [b"\x00", b"\xc2\x80", b"\xe0\xa0\x80", b"\xf0\x90\x80\x80",
               b"\x7f", b"\xdf\xbf", b"\xef\xbf\xbf", b"\xf4\x8f\xbf\xbf",
               b"\xef\xbf\xbe", b"\xef\xbf\xbd", b"\xee\x80\x80", b"\xf4\x90\x80\x80"]
    fixed += stress
    pieces = [b"a", b"\x00", b"\x7f", b"\x80", b"\xbf", b"\xc2", b"\xc3\xa9",
              b"\xe0", b"\xe2\x82\xac", b"\xed", b"\xed\xa0", b"\xf0",
              b"\xf0\x9f\x98\x80", b"\xf4", b"\xf4\x90", b"\xff", b"\xa0"]
    out = list(fixed)
    # The fixed cases are all kept; the count is of the random ones after.
    count += len(fixed)
    while len(out) < count:
        if rng.random() < 0.5:
            data = b"".join(rng.choice(pieces) for _ in range(rng.randint(1, 4)))
        else:
            data = bytes(rng.randrange(256) for _ in range(rng.randint(1, 5)))
        out.append(data)
    return [("utf8(%s, %d) == %s" % (c_bytes(d), len(d), str(utf8_valid(d)).lower()))
            for d in out]


def utf16_cases(rng, count):
    fixed = [[], [0x41], [0xD7FF], [0xD800], [0xDBFF], [0xDC00], [0xDFFF],
             [0xE000], [0xFFFF], [0xD800, 0xDC00], [0xDBFF, 0xDFFF],
             [0xD800, 0xD800], [0xDC00, 0xD800], [0xD800, 0x41],
             [0x41, 0xD800], [0xD83D, 0xDE00, 0x41], [0x41, 0xDC00, 0x42]]
    pool = [0x41, 0x7F, 0xD7FF, 0xD800, 0xDBFF, 0xDC00, 0xDFFF, 0xE000, 0xFFFF]
    out = list(fixed)
    while len(out) < count:
        out.append([rng.choice(pool) for _ in range(rng.randint(1, 4))])
    cases = []
    for units in out:
        items = ", ".join("0x%04x" % u for u in units)
        cases.append("utf16<%d>({%s}) == %s"
                     % (max(len(units), 1), items or "0", "true" if utf16_valid(units) else "false")
                     if units else "utf16_empty() == true")
    return cases


def utf32_cases(rng, count):
    fixed = [[0], [0x41], [0xD7FF], [0xD800], [0xDFFF], [0xE000], [0x10FFFF],
             [0x110000], [0xFFFFFFFF], [0x7FFFFFFF], [0x80000000],
             [0x41, 0xD800], [0x1F600, 0x41]]
    pool = [0, 0x41, 0xD7FF, 0xD800, 0xDFFF, 0xE000, 0x10FFFF, 0x110000,
            0x7FFFFFFF, 0x80000000, 0xFFFFFFFF]
    out = list(fixed)
    while len(out) < count:
        out.append([rng.choice(pool) for _ in range(rng.randint(1, 3))])
    return ["utf32<%d>({%s}) == %s" % (len(u), ", ".join("0x%xu" % x for x in u),
                                       "true" if utf32_valid(u) else "false")
            for u in out]


def parse_reference(text, low, high, signed):
    """std2::parse<T> of an integer: 0 and the value, or the error's number
    (1 empty, 2 invalid, 3 overflow) and 0. The rules: nothing is empty; one
    '+' is taken first, and a '-' may not follow it; a '-' is a sign for a
    signed type only; then digits, all of the text; a value outside the type
    is overflow, unless something that isn't a digit follows, which is
    invalid."""
    if text == "":
        return 1, 0
    i = 0
    if text[0] == "+":
        i = 1
        if text[i:i + 1] == "-":
            return 2, 0
    negative = False
    if text[i:i + 1] == "-":
        if not signed:
            return 2, 0
        negative = True
        i += 1
    digits = text[i:]
    if digits == "" or any(c not in "0123456789" for c in digits):
        return 2, 0
    value = -int(digits) if negative else int(digits)
    if value < low or value > high:
        return 3, 0
    return 0, value


def parse_cases(rng, count):
    types = [("int", INT_MIN, INT_MAX, True), ("unsigned", 0, 2**32 - 1, False),
             ("long long", -2**63, 2**63 - 1, True),
             ("unsigned char", 0, 255, False), ("short", -2**15, 2**15 - 1, True)]
    fixed = ["", "0", "-0", "+0", "+", "-", "+-1", "-+1", "--1", "++1", "007",
             " 1", "1 ", "1x", "x1", "0x10", "1e3", "1.0", "2147483647",
             "2147483648", "-2147483648", "-2147483649", "4294967295",
             "4294967296", "9223372036854775807", "9223372036854775808",
             "-9223372036854775808", "-9223372036854775809", "255", "256",
             "-1", "32767", "32768", "-32768", "-32769",
             "99999999999999999999999999", "99999999999999999999999999x",
             "00000000000000000000000000001", "-00000000000000000000000000001"]
    alphabet = "0123456789+- x"
    texts = list(fixed)
    while len(texts) < count:
        if rng.random() < 0.6:
            sign = rng.choice(["", "", "-", "+"])
            texts.append(sign + str(rng.choice([
                rng.randrange(0, 300), rng.randrange(0, 70000),
                rng.randrange(2**31 - 3, 2**31 + 3),
                rng.randrange(2**32 - 3, 2**32 + 3),
                rng.randrange(2**63 - 3, 2**63 + 3), rng.randrange(0, 2**70)])))
        else:
            texts.append("".join(rng.choice(alphabet) for _ in range(rng.randint(1, 6))))
    cases = []
    for k, text in enumerate(texts):
        name, low, high, signed = types[k % len(types)]
        error, value = parse_reference(text, low, high, signed)
        literal = str(value)
        if name == "long long":
            literal = "(-9223372036854775807LL - 1)" if value == -2**63 else "%dLL" % value
        elif name == "unsigned":
            literal = "%du" % value
        elif name == "int" and value == INT_MIN:
            literal = "(-2147483647 - 1)"
        cases.append('parsed<%s>("%s", %d, %s)' % (name, text, error, literal))
    return cases


def sort_cases(rng, count):
    fixed = [[], [1], [2, 1], [1, 1], [3, 1, 2], [1, 2, 3], [3, 2, 1],
             [0, 0, 0, 0], [INT_MAX, INT_MIN, 0], [5, 5, 1, 5, 1]]
    out = list(fixed)
    while len(out) < count:
        n = rng.randint(2, 14)
        out.append([rng.choice([rng.randint(-9, 9), rng.randint(-1000, 1000),
                                INT_MIN, INT_MAX]) for _ in range(n)])

    def lit(v):
        return "(-2147483647 - 1)" if v == INT_MIN else str(v)

    cases = []
    for values in out:
        if not values:
            continue
        cases.append("sorts<%d>({%s}, {%s})" % (
            len(values), ", ".join(map(lit, values)),
            ", ".join(map(lit, sorted(values)))))
    return cases


def checked_cases(rng, count):
    edges = [0, 1, -1, 2, -2, INT_MAX, INT_MIN, INT_MAX - 1, INT_MIN + 1,
             46340, 46341, -46340, -46341, 65536, -65536]
    pairs = [(a, b) for a in edges[:9] for b in edges[:9]]
    while len(pairs) < count:
        pairs.append((rng.choice(edges + [rng.randint(INT_MIN, INT_MAX)]),
                      rng.choice(edges + [rng.randint(-100000, 100000)])))

    def lit(v):
        return "(-2147483647 - 1)" if v == INT_MIN else str(v)

    cases = []
    for k, (a, b) in enumerate(pairs):
        op, name = [(lambda x, y: x + y, "add"), (lambda x, y: x - y, "sub"),
                    (lambda x, y: x * y, "mul")][k % 3]
        exact = op(a, b)
        fits = INT_MIN <= exact <= INT_MAX
        cases.append("checked_%s(%s, %s, %s, %s)"
                     % (name, lit(a), lit(b), "true" if fits else "false",
                        lit(exact) if fits else "0"))
    return cases


HEADER = '''// Tables of cases for std2 functions that have an exact specification:
// well-formed UTF-8, UTF-16 and UTF-32, std2::parse of an integer, std2::sort
// and the checked arithmetic of int. Each answer was worked out by
// test/tools/gen-constexpr-tables.py, in Python, and each case is checked in
// a constant expression and again when the program runs. The script, the
// constant evaluator and the compiled code must agree.
//
// Written by: python3 test/tools/gen-constexpr-tables.py --seed %(seed)d --count %(count)d
// Don't edit the tables: change the script and run it again.
// REQUIRES: safecxx
// RUN: %%safecxx -std=c++20 -fsyntax-only -fconstexpr-steps=20000000 -Xclang -verify %%s
// RUN: %%safecxx -std=c++20 -O1 %%s -lstdc++ -o %%t && %%t
// expected-no-diagnostics

#feature on safety
#include <std2.h>
#include <cstdio>

// Whether n bytes are well-formed UTF-8.
constexpr bool utf8(const char* p, std::size_t n) {
  return std2::string_view::is_valid_utf(std2::slice_from_raw_parts(p, n));
}

template<std::size_t N>
struct units16 { char16_t u[N]; };
template<std::size_t N>
constexpr bool utf16(units16<N> units) {
  return std2::u16string_view::is_valid_utf(std2::slice_from_raw_parts(units.u, N));
}
constexpr bool utf16_empty() {
  return std2::u16string_view::is_valid_utf(
      std2::slice_from_raw_parts(static_cast<const char16_t*>(nullptr), 0));
}

template<std::size_t N>
struct units32 { char32_t u[N]; };
template<std::size_t N>
constexpr bool utf32(units32<N> units) {
  return std2::u32string_view::is_valid_utf(std2::slice_from_raw_parts(units.u, N));
}

// Whether parse<T> of the text gives the error numbered 1 to 3 (empty,
// invalid, overflow), or for 0 the value.
template<class T>
constexpr bool parsed(std2::string_view text, int error, T value) safe {
  return match(std2::parse<T>(text)) -> bool {
    .ok(v) => error == 0 && v == value;
    .err(e) => error == static_cast<int>(e) + 1;
  };
}

template<std::size_t N>
struct ints { int v[N]; };
// Whether sorting the first array gives the second.
template<std::size_t N>
constexpr bool sorts(ints<N> values, ints<N> sorted) {
  std2::sort(std2::slice_from_raw_parts(values.v, N));
  for (std::size_t i = 0; i < N; ++i)
    if (values.v[i] != sorted.v[i]) return false;
  return true;
}

constexpr bool agrees(std2::optional<int> got, bool fits, int value) safe {
  return match(got) -> bool { .some(v) => fits && v == value; .none => !fits; };
}
constexpr bool checked_add(int a, int b, bool fits, int value) safe {
  return agrees(std2::checked_add(a, b), fits, value);
}
constexpr bool checked_sub(int a, int b, bool fits, int value) safe {
  return agrees(std2::checked_sub(a, b), fits, value);
}
constexpr bool checked_mul(int a, int b, bool fits, int value) safe {
  return agrees(std2::checked_mul(a, b), fits, value);
}

#define IN_A_CONSTANT_EXPRESSION(...) static_assert(__VA_ARGS__);
// Not inlined, so that the compiler can't work a case out beforehand.
[[gnu::noinline]] static int check(bool holds, const char* text) {
  if (!holds) std::printf("when run: %%s\\n", text);
  return holds ? 0 : 1;
}
#define WHEN_RUN(...) failed += check(__VA_ARGS__, #__VA_ARGS__);
'''


def table(name, cases):
    rows = ["#define %s(CASE) \\" % name]
    rows += ["  CASE(%s) \\" % c for c in cases]
    rows += ["", "%s(IN_A_CONSTANT_EXPRESSION)" % name,
             "static int run_%s() {" % name.lower(), "  int failed = 0;",
             "  %s(WHEN_RUN)" % name, "  return failed;", "}", ""]
    return "\n".join(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--count", type=int, default=150,
                        help="cases in each table")
    parser.add_argument("-o", "--output", default=DEFAULT_OUT)
    args = parser.parse_args()
    rng = random.Random(args.seed)
    tables = [
        ("UTF8", utf8_cases(rng, args.count)),
        ("UTF16", utf16_cases(rng, args.count // 2)),
        ("UTF32", utf32_cases(rng, args.count // 2)),
        ("PARSE", parse_cases(rng, args.count)),
        ("SORT", sort_cases(rng, args.count // 2)),
        ("CHECKED", checked_cases(rng, args.count)),
    ]
    out = [HEADER % {"seed": args.seed, "count": args.count}]
    out += [table(name, cases) for name, cases in tables]
    out.append("int main() {\n  return %s;\n}\n" % " + ".join(
        "run_%s()" % name.lower() for name, _ in tables))
    with open(args.output, "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    print("%s: %d cases" % (args.output, sum(len(c) for _, c in tables)))


if __name__ == "__main__":
    main()
