// Assigning to a member that has a destructor, in an object that was
// relocated as a whole, is a use of the uninitialized object, as in Rust
// ("assign to part of moved value"): the assignment would destroy the
// member's old value, which the relocation gave to another object. A member
// that was itself relocated out of an object whose other members are still
// initialized can be assigned again. Members without a destructor can be
// assigned one at a time (Rust rejects that too; here it is how a trivially
// default-constructed object is filled in), and only the members assigned
// can be read.
// Found by the differential test against rustc (test/tools/borrow-diff.py).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct S { int a; int b; };
struct T { std2::string a; int b; };
struct T2 { std2::string a; std2::string b; };

int whole_then_trivial_member() safe {
  S s{1, 2};
  S t = rel s; // expected-note {{'s' relocated here}}
  s.a = 9;
  int n = s.a + t.a;
  return n + s.b; // expected-error {{cannot use 's.b' of type 'int' after it was relocated}}
}

int whole_then_class_member() safe {
  T s{std2::string("x"), 2};
  T t = rel s; // expected-note {{'s' relocated here}}
  s.a = std2::string("y"); // expected-error {{cannot use 's' of type 'T' after it was relocated}}
  return t.b;
}

int in_one_branch(bool c) safe {
  T s{std2::string("x"), 2};
  if (c) { T t = rel s; } // expected-note {{'s' relocated here}}
  s.a = std2::string("y"); // expected-error {{cannot use 's' of type 'T' after it may have been relocated}}
  return 0;
}

// The object as a whole can be given a new value, and then its members
// assigned.
int reinitialized() safe {
  S s{1, 2};
  S t = rel s;
  s = S{3, 4};
  s.a = 9;
  return s.a + s.b + t.a;
}

// A member relocated out on its own is put back by an assignment.
std::size_t member_put_back() safe {
  T s{std2::string("x"), 2};
  std2::string taken = rel s.a;
  s.a = std2::string("yz");
  return s.a.size() + taken.size();
}

// Each member may have been relocated out on its own, on different paths;
// the object was never relocated as a whole, so a member can be put back.
std::size_t members_moved_separately(bool c, bool d) safe {
  T2 s{std2::string("x"), std2::string("y")};
  if (c) { std2::string a = rel s.a; }
  if (d) { std2::string b = rel s.b; }
  s.a = std2::string("z");
  return s.a.size();
}

// Putting every member back one at a time does not undo a relocation of the
// whole object.
int whole_then_each_member() safe {
  T2 s{std2::string("x"), std2::string("y")};
  T2 t = rel s; // expected-note {{'s' relocated here}}
  s.a = std2::string("z"); // expected-error {{cannot use 's' of type 'T2' after it was relocated}}
  s.b = std2::string("w");
  return 0;
}
