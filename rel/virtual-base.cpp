// A member of a virtual base class can't be relocated out of an object: the
// classes derived from the base share it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct V { int a; };
struct D : virtual V { int b; };

int f() safe {
  D d{};
  int s = rel d.a; // expected-error {{rel operand does not refer to an owned place}} \
                   // expected-note {{an owned place is a local variable or parameter, or a subobject of one; 'V' is a virtual base class, which classes derived from its class share}}
  return s;
}
