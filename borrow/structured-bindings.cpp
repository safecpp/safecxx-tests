// A structured binding names a member or an element of the object its
// declaration decomposes, so a use of the binding is a use of that place:
// borrows, writes, relocations and reads through it are checked. A binding
// into a legacy reference names part of what the reference refers to, which
// the borrow checker does not follow, so using one is an unsafe operation.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=ref -DBY_REFERENCE %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify=rel -DRELOCATE %s

#feature on safety
#include <std2.h>

struct P { int a; int b; };
struct Q { std2::vector<int> v; int n; };

#if defined(RELOCATE)

// A binding is not an owned place: the object is relocated as a whole.
int relocate_binding() safe {
  Q q{std2::vector<int>{}, 0};
  auto [v, n] = rel q;
  std2::vector<int> w = rel v; // rel-error {{rel operand does not refer to an owned place}} rel-note {{an owned place is a local variable or parameter, or a subobject of one; 'v' is a structured binding}}
  return n;
}

#elif !defined(BY_REFERENCE)

int write_while_borrowed() safe {
  P p{1, 2};
  auto [a, b] = p;
  const int^ r = ^const a; // expected-note {{shared borrow of a temporary created here}}
  a = 7; // expected-error {{cannot write to a temporary while it is borrowed}}
  return *r; // expected-note {{borrow later used here, through 'r'}}
}

// The bindings are disjoint places.
int disjoint() safe {
  P p{1, 2};
  auto [a, b] = p;
  const int^ r = ^const a;
  b = 7;
  return *r + b;
}

int dangling_element() safe {
  Q q{std2::vector<int>{}, 0};
  mut q.v.push_back(1);
  auto [v, n] = rel q;
  const int^ first = v[0]; // expected-note {{shared borrow of a temporary created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow a temporary while it is borrowed}}
  return *first + n; // expected-note {{borrow later used here, through 'first'}}
}

int array_elements() safe {
  int arr[2] = {1, 2};
  auto [x, y] = arr;
  int^ m = ^x; // expected-note {{mutable borrow of a temporary created here}}
  x = 3; // expected-error {{cannot write to a temporary while it is mutably borrowed}}
  return *m + y; // expected-note {{borrow later used here, through 'm'}}
}

int tuple_elements() safe {
  (int, int) t = (1, 2);
  auto [x, y] = t;
  int^ m = ^x; // expected-note {{mutable borrow of a temporary created here}}
  x = 3; // expected-error {{cannot write to a temporary while it is mutably borrowed}}
  return *m + y; // expected-note {{borrow later used here, through 'm'}}
}

#else

int through_reference() safe {
  P p{1, 2};
  auto& [a, b] = mut p;
  const int^ r = ^const a; // ref-error {{using a legacy reference is unsafe in a safe context}} ref-note {{wrap the statement in an 'unsafe' block}}
  p.a = 5;
  return *r;
}

int in_unsafe_block() safe {
  P p{1, 2};
  auto& [a, b] = mut p;
  unsafe { a = 3; }
  return p.a;
}

#endif
