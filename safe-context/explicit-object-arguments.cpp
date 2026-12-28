// The arguments of a member operator with an explicit object parameter are
// paired with its parameters one for one: the first argument is the object, and
// 'unsafe' on a later parameter is that parameter's.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++23 -fsyntax-only -Xclang -verify %s

#feature on safety

struct legacy { operator int() const; }; // expected-note {{declared here without 'safe'}}

struct buffer {
  int operator[](self^, unsafe int i) safe;
  int operator[](self^, int a, unsafe int i) safe;
  int at(self^, unsafe int i) safe;
  static int operator()(unsafe int i) safe;
};

void f(buffer b, const legacy^ l) safe {
  int i = mut b.at(*l);
  int j = mut b[*l];
  int k = mut b[1, *l];
  int m = mut b[*l, 1]; // expected-error {{'operator int', which is not 'safe'}} expected-note {{wrap the statement}}
  int n = b(*l);
}
