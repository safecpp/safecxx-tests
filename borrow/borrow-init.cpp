// A borrow has no null state: it must be initialized, cannot be default- or
// value-initialized, and makes an implicit default constructor deleted. A
// local borrow variable may be declared without an initializer; it must be
// assigned before use (init-analysis.cpp).
// Borrows cannot be thrown or caught.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int g = 0;

struct HasBorrow/(a) { int^/a p; }; // expected-note {{default constructor of 'HasBorrow' is implicitly deleted because field 'p' of borrow type 'int ^/a' (aka 'int ^') would not be initialized}} \
                                    // expected-note {{in implicit initialization of field 'p' with omitted initializer}}

struct WithInit { int^/static p = ^g; };

struct UserCtor/(a) {
  int^/a p;               // expected-note {{declared here}}
  UserCtor() {}           // expected-error {{constructor for 'UserCtor' must explicitly initialize the borrow member 'p'}}
  UserCtor(int^/a q) : p(q) {}
};

int^ global; // expected-error {{variable of borrow type 'int ^' must be initialized}}
int^ global_ok = ^g;

void locals() {
  int x = 0;
  int^ a;           // deferred initialization; see init-analysis.cpp
  int^ b{};         // expected-error {{variable of borrow type 'int ^' must be initialized}}
  int^ arr[2];      // expected-error {{variable of borrow type 'int ^' must be initialized}}
  int^ ok = ^x;
  HasBorrow h;      // expected-error {{call to implicitly-deleted default constructor of 'HasBorrow'}}
  HasBorrow h2{};   // expected-error {{member of borrow type 'int ^/a' (aka 'int ^') must be initialized}}
  HasBorrow h3{^x};
  WithInit w;
  int^* n = new int^;      // expected-error {{new expression of borrow type 'int ^' must be initialized}}
  int^* n2 = new int^(^x);
  delete n2;
  (void)ok;
  (void)h3;
  (void)w;
}

void throws(int^ p) {
  throw p;  // expected-error {{cannot throw an exception of borrow type 'int ^'}}
}

void throws_expr() {
  int x = 0;
  throw ^x; // expected-error {{cannot throw an exception of borrow type 'int ^'}}
}

void catches() {
  try {
  } catch (int^ p) {  // expected-error {{cannot catch an exception of borrow type 'int ^'}}
  }
  try {
  } catch (const int^& p) { // expected-error {{cannot catch an exception of borrow type}}
  }
}
