// A lambda that captures 'this' holds a pointer, which nothing ties to the
// object's lifetime, so a safe lambda can't use it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

struct S {
  int a;
  void f() {
    auto l = [this]() safe { return a; }; // expected-error {{using the 'this' that a lambda captured, which may outlive the object it points to, is unsafe in a safe context}} \
                                          // expected-note {{wrap the statement in an 'unsafe' block}}
    l();
  }
};
