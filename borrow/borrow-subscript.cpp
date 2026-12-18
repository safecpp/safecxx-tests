// Subscripts and dereferences involving borrows, as in Circle 226:
//  - 'b[i]' through a borrow subscripts the borrowed object: a '[T; N]'
//    array, or a class whose 'operator[]' is chosen by the borrow's
//    mutability ('self^' through 'T^', 'const self^' through 'const T^');
//  - an overloaded 'x[i]' or '*x' that returns a borrow designates the
//    borrowed object (an lvalue), as the built-in operators do. Named calls,
//    'x.operator[](i)' and 'x(...)' still give the borrow.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct V {
  int a[4];
  int^ operator[](self^, unsigned i) safe { return ^self->a[i]; }
  const int^ operator[](const self^, unsigned i) safe { return ^self->a[i]; }
  const int^ operator*(const self^) safe { return ^self->a[0]; }
  const int^ operator()(const self^, int) safe { return ^self->a[0]; }
  const int^ get(const self^) safe { return ^self->a[0]; }
};

int through_borrows([int; 4]^ s, const [int; 4]^ c, V^ m, const V^ k) safe {
  s[0] = 1;
  int x = c[1];
  m[0] = 2;
  int y = k[1];
  const int^ r = k[2];
  return x + y + *r;
}

int on_objects() safe {
  V v{};
  mut v[0] = 4;
  (^v)[1] = 5;
  int a = v[1];
  int b = (^const v)[0];
  int c = *v;
  const int^ d = v.get();
  return a + b + c + *d;
}

// Instantiation rebuilds both forms.
template<class T>
int in_template(T^ m, const T^ k, [int; 4]^ s) safe {
  m[0] = 7;
  s[1] = k[0];
  return **k + s[1];
}

template<class T>
int non_dependent(V^ m) safe {
  m[0] = 8;
  return m[0] + *V{};
}

int instantiate() safe {
  V v{};
  V u{};
  [int; 4] s{};
  int r = in_template(^v, ^const u, ^s);
  return r + non_dependent<int>(^v);
}

#ifndef PRINT
void errors(const V^ k) safe {
  int a = *k[0];        // expected-error {{indirection requires pointer operand ('int' invalid)}}
  int b = (*k)(1);      // expected-error {{cannot initialize a variable of type 'int' with an rvalue of type 'const int ^'}}
  int c = k.get();      // expected-error {{cannot initialize a variable of type 'int' with an rvalue of type 'const int ^'}}
  int d = k.operator[](0); // expected-error {{cannot initialize a variable of type 'int' with an rvalue of type 'const int ^'}}
  k[0] = 1;             // expected-error {{read-only variable is not assignable}}
}
#endif
