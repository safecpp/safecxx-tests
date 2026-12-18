// 'mut' on a call through an implicit 'this' puts the whole postfix
// expression in the mutable context, as it does for an explicit object:
// `mut First()->Set(1)` mutates the object First() returns.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct N {
  N* First();
  const N* First() const;
  void Set(int);
  N& Ref();
};

struct E : N {
  void implicit_this() { mut First()->Set(1); }
  void explicit_this() { mut this->First()->Set(1); }
  void through_pointer(N* n) { mut n->First()->Set(1); }
  void reference_result() { mut Ref().Set(1); }

  // Without 'mut' the object First() returns is outside the mutable context.
  void needs_mut() {
    First()->Set(1); // expected-error {{calling non-const member function 'Set' requires the object in the mutable context; write 'mut' before the expression}}
  }
};
