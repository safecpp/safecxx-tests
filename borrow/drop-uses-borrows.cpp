// A destructor may use the borrows its object holds, so a drop is a use of
// them wherever it happens:
//  - at the end of a by-value parameter, a loan reached through one of its
//    members conflicts even through a dereference, when the member's class
//    has a user-provided destructor (rustc's E0713);
//  - an assignment of class type destroys the old value after evaluating
//    the new one;
//  - a temporary match operand is destroyed at the end of its
//    full-expression, so a borrow of it can't leave the statement.
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct S { std2::box<unsigned> _0; };

struct Replaces/(a) {
  S^/a _0;
  ~Replaces() safe { *self._0 = S { std2::box<unsigned>(0u) }; }
};

auto through_destructor/(a)(Replaces/a v) safe -> const unsigned^/a {
  const S^/a inner = ^const *v._0; // expected-note {{shared borrow of '*v._0' created here}}
  return ^const *inner->_0; // expected-error {{cannot drop 'v' while it is borrowed}} \
                            // expected-note {{borrow later used here, through 'v'}}
}

struct NoDtor/(a) { S^/a _0; };

auto without_destructor/(a)(NoDtor/a v) safe -> const unsigned^/a {
  const S^/a inner = ^const *v._0;
  return ^const *inner->_0;
}

struct Pushes/(a) {
  std2::vector<int>^/a v;
  ~Pushes() safe { mut self.v->push_back(1); }
};

void assignment_drops_old_value() safe {
  std2::vector<int> a { 1 };
  std2::vector<int> b { 2 };
  Pushes w { ^a }; // expected-note {{mutable borrow of 'a' created here}}
  const int^ p = ^const a[0]; // expected-error {{cannot borrow 'a' while it is mutably borrowed}}
  w = Pushes { ^b }; // expected-note {{borrow later used here, through 'w'}}
  std2::println(*p);
}

void after_the_assignment() safe {
  std2::vector<int> a { 1 };
  std2::vector<int> b { 2 };
  Pushes w { ^a };
  w = Pushes { ^b };
  const int^ p = ^const a[0];
  std2::println(*p);
}

struct Foo { std2::box<int> f0; };

auto escapes_match_temporary/(a)() safe -> const std2::box<int>^/a {
  const std2::box<int>^ x =
      match(Foo{std2::box<int>(3)}) -> const std2::box<int>^ { // expected-error {{cannot drop a temporary while it is borrowed}}
        [^const b] => b; // expected-note {{shared borrow of a temporary created here}}
      };
  return x; // expected-note {{borrow later used here, through 'x'}}
}

int reads_match_temporary() safe {
  return match(Foo{std2::box<int>(3)}) -> int { [^const b] => **b; };
}

int use(const std2::box<int>^ b) safe { return **b; }

int passes_match_temporary() safe {
  return use(match(Foo{std2::box<int>(3)}) -> const std2::box<int>^ {
    [^const b] => b;
  });
}
