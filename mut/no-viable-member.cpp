// When no overload of a member function can be called because the object
// isn't in the mutable context, a note says that 'mut' is what is missing.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct S {
  void set(int); // expected-note {{candidate function not viable: 'this' argument has type 'const S', but method is not marked const}}
  void set(int, int); // expected-note {{candidate function not viable: requires 2 arguments, but 1 was provided}}
};

void f(S s) safe {
  s.set(1); // expected-error {{no matching member function for call to 'set'}} \
            // expected-note {{without 'mut', only const member functions can be called on this object}}
}
