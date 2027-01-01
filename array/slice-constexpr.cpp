// Slices in constant expressions: a borrow of a slice can be made from an
// array or from a pointer and a count, passed to functions, kept in locals,
// indexed, written through and asked for its length. An index outside the
// slice, and a slice of more elements than exist, are not constant
// expressions. A borrow of a slice can be a constant itself.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

constexpr int sum(const [char; dyn]^ s) safe {
  int t = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i) t += s[i] - '0';
  return t;
}

// From an array, a Safe C++ one and a built-in one.
constexpr [char; 3] digits = {'1', '2', '3'};
static_assert(sum(^const digits) == 6);
constexpr char text[] = "4567";
constexpr int from_pointer(const char* p, std::size_t n) {
  return sum(std2::slice_from_raw_parts(p, n));
}
static_assert(from_pointer(text, 4) == 22);
// Part of an array, and none of it.
static_assert(from_pointer(text + 1, 2) == 11);
static_assert(from_pointer(text + 4, 0) == 0);
static_assert(from_pointer(nullptr, 0) == 0);
// All five elements of the array, with its terminating null, and no more.
constexpr std::size_t counted(const char* p, std::size_t n) {
  return (*std2::slice_from_raw_parts(p, n))~length;
}
static_assert(counted(text, 5) == 5);
constexpr std::size_t one_too_many = counted(text, 6); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to 'counted(&text[0], 6)'}} \
                                                       // expected-note@*:* {{cannot refer to element 6 of array of 5 elements in a constant expression}} \
                                                       // expected-note@-3 {{in call to 'slice_from_raw_parts<char>(&text[0], 6)'}}

// A local, a copy of the borrow, and a call that passes it on.
constexpr int twice(const [char; dyn]^ s) safe {
  const [char; dyn]^ t = s;
  return sum(s) + sum(t);
}
static_assert(twice(^const digits) == 12);

// Writing through a mutable borrow.
constexpr int fill() safe {
  [int; 4] a{};
  {
    [int; dyn]^ s = ^a;
    for (std::size_t i = 0; i < (*s)~length; ++i) s[i] = static_cast<int>(i) * 2;
  }
  return a[1] + a[3];
}
static_assert(fill() == 8);

// The length of an array, and a pointer to the elements.
constexpr std::size_t lengths(const [char; dyn]^ s) safe {
  return (*s)~length + digits~length;
}
static_assert(lengths(^const digits) == 6);
constexpr char first(const [char; dyn]^ s) {
  return *(*s)~as_pointer;
}
static_assert(first(^const digits) == '1');

// A slice in a class.
struct view/(a) {
  const [char; dyn]^/a s;
  constexpr int total(const self^) safe { return sum(self->s); }
};
constexpr int in_class() safe {
  view v{^const digits};
  return v.total();
}
static_assert(in_class() == 6);

// The same functions run too.
int at_run_time(const [char; dyn]^ s) safe { return sum(s) + fill(); }

constexpr int past(const [char; dyn]^ s) safe { return s[3]; } // expected-note {{cannot refer to element 3 of array of 3 elements in a constant expression}}
constexpr int bad_index = past(^const digits); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to 'past({&digits.__elems[0], 3})'}}

constexpr int bad_count = from_pointer(text, 9); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to 'from_pointer(&text[0], 9)'}} \
                                                // expected-note@*:* {{cannot refer to element 9 of array of 5 elements in a constant expression}} \
                                                // expected-note@23 {{in call to 'slice_from_raw_parts<char>(&text[0], 9)'}}

// A borrow of a slice as a constant: at namespace scope, in a class, and
// made from part of an array. One of a local is not a constant, as a pointer
// to a local isn't.
constexpr const [char; dyn]^ kept = ^const digits;
constexpr const [char; dyn]^ part = std2::slice_from_raw_parts(text + 1, 2);
static_assert((*kept)~length == 3 && kept[1] == '2' && part[0] == '5');
static_assert(sum(kept) == 6 && sum(part) == 11);
struct holder { const [char; dyn]^/static s; int tag; };
constexpr holder held{^const digits, 7};
static_assert(sum(held.s) == 6 && held.tag == 7);
void locals() {
  [char; 2] local{'1', '2'};
  constexpr const [char; dyn]^ bad = ^const local; // expected-error {{must be initialized by a constant expression}} expected-note {{pointer to subobject of 'local' is not a constant expression}}
  // expected-note@-2 {{declared here}}
}
