// display's try_fmt reports running out of memory where fmt panics. Every
// std2 type that implements display writes the same text through both, and
// with no memory its try_fmt returns false; try_format then returns none.
// A type of the program's own does the same once it overrides try_fmt; one
// that leaves the default still panics, which the second RUN line checks.
// The nothrow operator new is replaced here so that it fails on request.
//
// Every value is made before allocations are made to fail, and nothing
// here allocates while they do except the function under test.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t
// RUN: not --crash %t default 2>&1 | FileCheck %s

#include <cstdlib>
#include <cstring>
#include <new>

static bool fail_allocations = false;

void* operator new(std::size_t n, const std::nothrow_t&) noexcept {
  return fail_allocations ? nullptr : std::malloc(n ? n : 1);
}

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// A type that implements only fmt: try_fmt is the default, which calls it.
struct plain_point {
  int x;
  int y;
};

impl plain_point : display {
  void fmt(const self^, string^ out) safe override {
    out.append("(");
    impl<int, display>::fmt(^const self->x, ^*out);
    out.append("; ");
    impl<int, display>::fmt(^const self->y, ^*out);
    out.append(")");
  }
};

// A type that writes its text in try_fmt, with the string's try_ members.
struct careful_point {
  int x;
  int y;
};

impl careful_point : display {
  void fmt(const self^, string^ out) safe override {
    if (!impl<careful_point, display>::try_fmt(self, out)) panic("memory allocation failed");
  }
  bool try_fmt(const self^, string^ out) safe override {
    return out.try_append("<") &&
           impl<int, display>::try_fmt(^const self->x, ^*out) &&
           out.try_append("; ") &&
           impl<int, display>::try_fmt(^const self->y, ^*out) &&
           out.try_append(">");
  }
};

// With memory, try_fmt writes what fmt writes; without, it reports it.
template<class T>
void check(const T^ x) {
  string plain = display_string<T>(x);
  assert(!plain.empty());
  assert(try_display_string<T>(x).or_panic() == plain);
  fail_allocations = true;
  bool refused = try_display_string<T>(x).is_none();
  fail_allocations = false;
  assert(refused);
}

void std2_types() {
  int number = -42;
  double real = 2.5;
  bool flag = true;
  char letter = 'x';
  char32_t wide = U'é';
  string_view view = "view";
  string text("text");
  check(^const number);
  check(^const real);
  check(^const flag);
  check(^const letter);
  check(^const wide);
  check(^const view);
  check(^const text);

  const int^ borrowed = ^const number;
  check(^const borrowed);
  box<int> boxed(1);
  rc<string> counted(string("rc"));
  arc<int> shared(3);
  check(^const boxed);
  check(^const counted);
  check(^const shared);

  parse_error bad_number = parse_error::overflow;
  env_error bad_variable = env_error::not_present;
  io_error bad_file{2};
  check(^const bad_number);
  check(^const bad_variable);
  check(^const bad_file);

  [int; 3] array = {1, 2, 3};
  vector<string> names = {string("a, b"), string("c")};
  deque<int> queue = {1, 2};
  set<int> ordered = {2, 1};
  flat_set<int> flat = {2, 1};
  unordered_set<int> hashed = {7};
  check(^const array);
  check(^const names);
  check(^const queue);
  check(^const ordered);
  check(^const flat);
  check(^const hashed);
  assert(display_string(^const names) == "[\"a, b\", \"c\"]");

  map<string, int> ages;
  mut ages.insert(string("Ada"), 36);
  flat_map<int, int> squares;
  mut squares.insert(3, 9);
  unordered_map<int, char> letters;
  mut letters.insert(1, '\n');
  check(^const ages);
  check(^const squares);
  check(^const letters);

  pair<int, string> both(1, string("one"));
  (int, string, bool) triple = (1, string("one"), false);
  (int,) single = (5,);
  optional<int> some = .some(4);
  optional<int> none = .none;
  expected<int, string> ok = .ok(1);
  expected<int, string> err = .err(string("bad"));
  check(^const both);
  check(^const triple);
  check(^const single);
  check(^const some);
  check(^const none);
  check(^const ok);
  check(^const err);

  chrono::duration span = chrono::milliseconds(-1500);
  chrono::date_time date{};
  date.year = -44;
  date.month = 3;
  date.day = 15;
  date.nanosecond = 500;
  chrono::weekday day = chrono::weekday::friday;
  chrono::time_point<chrono::system_clock> now = chrono::system_clock::now();
  check(^const span);
  check(^const date);
  check(^const day);
  check(^const now);
  assert(display_string(^const span) == "-1.5s");
}

void own_types() {
  plain_point plain{1, 2};
  careful_point careful{1, 2};
  assert(display_string(^const plain) == "(1; 2)");
  assert(try_display_string(^const plain).or_panic() == "(1; 2)");  // the default
  check(^const careful);
  assert(display_string(^const careful) == "<1; 2>");

  // What was written before memory ran out stays in the string.
  string out;
  assert(mut out.try_reserve(1));
  fail_allocations = true;
  bool written = impl<careful_point, display>::try_fmt(^const careful, ^out);
  fail_allocations = false;
  assert(!written && out == "<");
}

void formats() {
  careful_point careful{1, 2};
  vector<int> numbers = {1, 2, 3};
  optional<string> name = .some(string("Ada"));
  assert(try_format("{} {} {}", careful, numbers, name).or_panic() ==
         format("{} {} {}", careful, numbers, name));
  assert(try_format("{:>8}|", careful).or_panic() == "  <1; 2>|");

  // The text of each argument comes from its try_fmt, so this is none where
  // format panics.
  fail_allocations = true;
  bool none_own = try_format("{}", careful).is_none();
  bool none_vector = try_format("{}", numbers).is_none();
  bool none_optional = try_format("{:>8}", name).is_none();
  fail_allocations = false;
  assert(none_own && none_vector && none_optional);
  assert(try_format("{}", careful).or_panic() == "<1; 2>");
}

int main(int argc, char** argv) {
  if (argc > 1 && std::strcmp(argv[1], "default") == 0) {
    // A type that doesn't override try_fmt has nothing to report with.
    plain_point plain{1, 2};
    fail_allocations = true;
    bool written = try_display_string(^const plain).is_some();
    // CHECK: memory allocation failed
    return written ? 0 : 1;
  }
  std2_types();
  own_types();
  formats();
}
