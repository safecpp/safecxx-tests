// Errors in calls through interfaces: a type without an impl, directly and
// in a template, and a name that is neither a member of the impl nor a
// default. A member of the object's class hides an interface's name.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

interface IShape {
  int area(const self^) safe;
  int sides(const self^) safe { return 0; }
};

struct Square { int w; };
struct Nope {};

impl Square : IShape {
  int area(const self^) safe override { return self->w; }
};

int calls(Square s, Nope n) safe {
  int a = n.IShape::area(); // expected-error {{'Nope' does not implement interface 'IShape'}}
  int b = s.IShape::perimeter(); // expected-error {{no member named 'perimeter' in 'impl<Square, IShape>'}}
  int c = impl<Nope, IShape>::area(n); // expected-error {{'Nope' does not implement interface 'IShape'}}
  return a + b + c;
}

// A member of the object's class hides an interface of the same name: here
// an alias of its base class.
struct ShadowBase { int area() const safe { return 1; } };
struct Shadow : ShadowBase { using IShape = ShadowBase; };
int shadow(Shadow s) safe { return s.IShape::area(); }

template<class T>
int generic(T t) safe {
  return t.IShape::area(); // expected-error {{'Nope' does not implement interface 'IShape'}}
}
int inst(Nope n) safe { return generic(n); } // expected-note {{in instantiation of}}
