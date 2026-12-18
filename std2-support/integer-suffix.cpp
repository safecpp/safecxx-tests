// Sized integer literal suffixes i8..i64 and ui8..ui64 under safety. The
// types follow Circle 226: i8 is char (as with MSVC's suffix), i64/ui64 are
// (unsigned) long long, and a value that doesn't fit is an error. There is
// no i128 or u8 spelling. Legacy code keeps the invalid-suffix error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=legacy -DLEGACY %s

#ifndef LEGACY
#feature on safety
#endif

template<typename A, typename B> struct same { static constexpr bool value = false; };
template<typename A> struct same<A, A> { static constexpr bool value = true; };

#ifndef LEGACY
static_assert(same<decltype(5i8), char>::value);
static_assert(same<decltype(5i16), short>::value);
static_assert(same<decltype(5i32), int>::value);
static_assert(same<decltype(5i64), long long>::value);
static_assert(same<decltype(5ui8), unsigned char>::value);
static_assert(same<decltype(5ui16), unsigned short>::value);
static_assert(same<decltype(5ui32), unsigned>::value);
static_assert(same<decltype(5ui64), unsigned long long>::value);
static_assert(same<decltype(0x7fi8), char>::value);
static_assert(same<decltype(5'0i16), short>::value);
static_assert(same<decltype(-5i16), int>::value);
static_assert(-32768i32 == -32768 && 0xffffui16 == 65535);
static_assert(127i8 == 127 && 255ui8 == 255);

int a = 128i8;     // expected-error {{integer literal is too large for its suffix type 'char'}}
int b = 0x80i8;    // expected-error {{integer literal is too large for its suffix type 'char'}}
int c = 256ui8;    // expected-error {{integer literal is too large for its suffix type 'unsigned char'}}
int d = 0x10000ui16; // expected-error {{integer literal is too large for its suffix type 'unsigned short'}}
int e = 5i128;     // expected-error {{invalid suffix 'i128' on integer constant}}
int f = 5u8;       // expected-error {{invalid suffix 'u8' on integer constant}}
int g = 5i16u;     // expected-error {{invalid suffix 'i16u' on integer constant}}
double h = 1.5i16; // expected-error {{invalid suffix 'i16' on floating constant}}
#else
int a = 5i16;  // legacy-error {{invalid suffix 'i16' on integer constant}}
int b = 5ui32; // legacy-error {{invalid suffix 'ui32' on integer constant}}
#endif
