// The length of a slice and the method table of a 'dyn' object go with every
// way of naming one: conditional and match results, captures and members of
// reference type, std::addressof, std::move, thread_local references,
// expressions with temporaries to destroy, and variadic arguments.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt.exe
// RUN: %t.opt.exe

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <utility>

#feature on safety

using S = [int; dyn];

#define CHECK(...) \
  do { unsafe { if (!(__VA_ARGS__)) { std::printf("%d: %s\n", __LINE__, #__VA_ARGS__); std::abort(); } } } while (0)

interface get { int value(const self^) safe; };
struct one { int x; };
struct two { long pad; int x; };
impl one : get { int value(const self^) safe override { return self->x; } };
impl two : get { int value(const self^) safe override { return self->x * 100; } };

std::size_t length(const S^ s) safe { return (*s)~length; }

std::size_t pick_length(bool c, const S^ a, const S^ b) safe { return (c ? *a : *b)~length; }
int pick_last(bool c, const S^ a, const S^ b) safe {
  const S^ s = ^const (c ? *a : *b);
  return s[(*s)~length - 1];
}
int pick_dyn(bool c, const dyn get^ a, const dyn get^ b) safe { return (c ? *a : *b).value(); }

auto match_ref(int c, const S^ a, const S^ b) -> const S& {
  return match(c) -> const S& { 0 => *a; _ => *b; };
}

std::size_t captured(const S^ s) safe {
  return match(*s) {
    [_, rest @ ..] => [&]() safe { return rest~length; }();
    [] => std::size_t(99);
  };
}

struct holder { const S& s; const dyn get& d; };

struct temporary/(a) {
  const S^/a p;
  int^/a count;
  ~temporary() safe { *count += 1; }
  const S& s() const { return *p; }
};

[int; 5] shared{1, 2, 3, 4, 5};
thread_local const S& local = *(const S^)^const shared;

int sum(int a, int b, int c, int d, int e, ...) {
  va_list ap;
  va_start(ap, e);
  const S* s = va_arg(ap, const S*);
  int last = va_arg(ap, int);
  va_end(ap);
  return (int)(*s)~length * 10 + (*s)[1] + last;
}

int main() safe {
  [int; 2] a{1, 2};
  [int; 3] b{3, 4, 5};
  one o{7};
  two t{0, 8};
  CHECK(pick_length(true, ^const a, ^const b) == 2);
  CHECK(pick_length(false, ^const a, ^const b) == 3);
  CHECK(pick_last(true, ^const a, ^const b) == 2);
  CHECK(pick_last(false, ^const a, ^const b) == 5);
  CHECK(pick_dyn(true, ^const o, ^const t) == 7);
  CHECK(pick_dyn(false, ^const o, ^const t) == 800);
  CHECK(captured(^const b) == 2);
  unsafe {
    const S^ sa = ^const a;
    const S^ sb = ^const b;
    CHECK(match_ref(0, sa, sb)~length == 2);
    CHECK(match_ref(1, sa, sb)~length == 3);
    CHECK((*std::addressof(*sb))~length == 3);
    CHECK((*__builtin_addressof(*sb))~length == 3);
    CHECK(std::as_const(*sb)~length == 3);
    S^ ma = ^a;
    CHECK(std::move(*ma)~length == 2);
    const dyn get^ dt = ^const t;
    CHECK(std::addressof(*dt)->value() == 800);
    holder h{*sb, *dt};
    CHECK(h.s~length == 3);
    CHECK(h.s[2] == 5);
    CHECK((*&h.s)~length == 3);
    CHECK(h.d.value() == 800);
    const auto& [hs, hd] = h;
    CHECK(hs~length == 3);
    CHECK(hd.value() == 800);
    int destroyed = 0;
    const S& ts = temporary{sb, ^destroyed}.s();
    CHECK(destroyed == 1);
    CHECK(ts~length == 3);
    CHECK(local~length == 5);
    CHECK(local[4] == 5);
    CHECK(sum(1, 2, 3, 4, 5, &*sb, 6) == 40);
  }
}
