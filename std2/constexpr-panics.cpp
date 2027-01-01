// What ends the program when it runs is an error in a constant expression:
// an index or a range outside a slice or an array, taking the value of an
// empty optional or of an expected that holds the other alternative,
// division by zero, arithmetic and shifts out of range, text that isn't
// well-formed, and a call of panic. None of these can give a constant a
// value.
//
// A panic of std2 is reported as a call of panic_in_constant_expression,
// which is not constexpr, under the note for the call that panicked.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

// Eleven of the cases below panic in std2.
// expected-note@*:* 11 {{non-constexpr function 'panic_in_constant_expression' cannot be used in a constant expression}}

constexpr [int; 3] a{1, 2, 3};

// Indexes and ranges.
constexpr int index(const [int; dyn]^ s, std::size_t i) safe { return s[i]; } // expected-note {{cannot refer to element 3 of array of 3 elements in a constant expression}}
constexpr int n1 = index(^const a, 3); // expected-error {{must be initialized by a constant expression}}
static_assert(index(^const a, 2) == 3);
constexpr int array_index(std::size_t i) safe { [int; 2] b{1, 2}; return b[i]; } // expected-note {{read of dereferenced one-past-the-end pointer is not allowed in a constant expression}}
constexpr int n2 = array_index(2); // expected-error {{must be initialized by a constant expression}}
constexpr int sub(const [int; dyn]^ s) safe { return std2::subslice(s, 2, 5)[0]; }
constexpr int n3 = sub(^const a); // expected-error {{must be initialized by a constant expression}}
constexpr int split(const [int; dyn]^ s) safe { auto halves = std2::split_at(s, 4); return 0; }
constexpr int n4 = split(^const a); // expected-error {{must be initialized by a constant expression}}
constexpr int rotate() safe { [int; 2] b{1, 2}; [int; dyn]^ s = ^b; std2::rotate(s, 3); return 0; }
constexpr int n5 = rotate(); // expected-error {{must be initialized by a constant expression}}
constexpr int copy() safe {
  [int; 2] b{1, 2};
  [int; 3] c{};
  [int; dyn]^ to = ^c;
  const [int; dyn]^ from = ^const b;
  std2::copy(from, to);
  return 0;
}
constexpr int n6 = copy(); // expected-error {{must be initialized by a constant expression}}

// optional and expected.
constexpr int n7 = std2::optional<int>(.none).or_panic(); // expected-error {{must be initialized by a constant expression}}
constexpr int expect() safe { return std2::optional<int>(.none).expect("a value"); }
constexpr int n8 = expect(); // expected-error {{must be initialized by a constant expression}}
constexpr int n9 = std2::expected<int, char>(.err('e')).or_panic(); // expected-error {{must be initialized by a constant expression}}
constexpr char n10 = std2::expected<int, char>(.ok(1)).err_or_panic(); // expected-error {{must be initialized by a constant expression}}
static_assert(std2::optional<int>(.some(4)).or_panic() == 4);

// Arithmetic.
constexpr int divide(int x, int y) safe { return x / y; } // expected-note {{division by zero}} expected-note {{value 2147483648 is outside the range of representable values of type 'int'}}
constexpr int n11 = divide(1, 0); // expected-error {{must be initialized by a constant expression}}
constexpr int n12 = divide(-2147483647 - 1, -1); // expected-error {{must be initialized by a constant expression}}
constexpr int remainder(int x, int y) safe { return x % y; } // expected-note {{division by zero}}
constexpr int n13 = remainder(1, 0); // expected-error {{must be initialized by a constant expression}}
constexpr int shift(int x, int n) safe { return x << n; } // expected-note {{shift count 40 >= width of type 'int' (32 bits)}}
constexpr int n14 = shift(1, 40); // expected-error {{must be initialized by a constant expression}}
constexpr int add(int x, int y) safe { return x + y; } // expected-note {{value 2147483648 is outside the range of representable values of type 'int'}}
constexpr int n15 = add(2147483647, 1); // expected-error {{must be initialized by a constant expression}}
static_assert(std2::checked_add(2147483647, 1).is_none());

// Text.
constexpr std2::string_view n16 = std2::string_view("hello").substr(6); // expected-error {{must be initialized by a constant expression}}
constexpr int ill_formed() safe {
  [char; 1] b{static_cast<char>(0xff)};
  const [char; dyn]^ s = ^const b;
  return static_cast<int>(std2::string_view(s).size());
}
constexpr int n17 = ill_formed(); // expected-error {{must be initialized by a constant expression}}
constexpr int part_of_a_character() safe {
  std2::string_view s = "h\u00e9";
  return static_cast<int>(s.substr(0, 2).size());
}
constexpr int n18 = part_of_a_character(); // expected-error {{must be initialized by a constant expression}}

// A panic of the program's own, in the arm that is taken.
constexpr int arm(int x) safe { return match(x) -> int { 0 => 1; _ => std2::panic("no"); }; }
constexpr int n19 = arm(5); // expected-error {{must be initialized by a constant expression}}
static_assert(arm(0) == 1);
