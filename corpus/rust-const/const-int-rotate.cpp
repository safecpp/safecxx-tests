// Rotations in constants, of unsigned and signed values, by nothing, by
// more than the width and by a multiple of it. Rust's rotate_left and
// rotate_right are rotl and rotr.
//
// Translated from rust-lang/rust tests/ui/consts/const-int-rotate-rpass.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
#include <std2.h>

constexpr unsigned LEFT = std2::rotl(0x10000b3u, 8);
constexpr unsigned RIGHT = std2::rotr(0xb301u, 8);
// 124 bits, to see that a count above the width is reduced.
constexpr short LEFT_OVERFLOW = std2::rotl((short)0, 124);
constexpr short RIGHT_OVERFLOW = std2::rotr((short)0, 124);
constexpr unsigned short ONE_LEFT_OVERFLOW = std2::rotl((unsigned short)1, 124);
constexpr unsigned short ONE_RIGHT_OVERFLOW = std2::rotr((unsigned short)1, 124);
constexpr unsigned short NON_ZERO_LEFT_OVERFLOW = std2::rotl((unsigned short)0b10, 124);
constexpr unsigned short NON_ZERO_RIGHT_OVERFLOW = std2::rotr((unsigned short)0b10, 124);
constexpr signed char ZERO_ROTATE_LEFT = std2::rotl((signed char)0b00100001, 0);
constexpr signed char ZERO_ROTATE_RIGHT = std2::rotr((signed char)0b01111001, 0);
constexpr int MULTIPLE_ROTATE_LEFT = std2::rotl(0b00100001, 128);
constexpr int MULTIPLE_ROTATE_RIGHT = std2::rotr(0b00100001, 128);

static_assert(LEFT == 0xb301);
static_assert(RIGHT == 0x010000b3);
static_assert(LEFT_OVERFLOW == 0);
static_assert(RIGHT_OVERFLOW == 0);
static_assert(ONE_LEFT_OVERFLOW == 0b0001000000000000);
static_assert(ONE_RIGHT_OVERFLOW == 0b00010000);
static_assert(NON_ZERO_LEFT_OVERFLOW == 0b0010000000000000);
static_assert(NON_ZERO_RIGHT_OVERFLOW == 0b0000000000100000);
static_assert(ZERO_ROTATE_LEFT == 0b00100001);
static_assert(ZERO_ROTATE_RIGHT == 0b01111001);
static_assert(MULTIPLE_ROTATE_LEFT == 0b00100001);
static_assert(MULTIPLE_ROTATE_RIGHT == 0b00100001);
