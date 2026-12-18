// Borrow types 'T^' and 'const T^', borrow expressions '^x' and '^const x',
// dereference through a borrow, and the conversion of a mutable borrow to a
// shared borrow. Borrows are represented as pointers.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -fexperimental-new-constant-interpreter %s
// RUN: %safecxx -std=c++20 -fsyntax-only -DVALID -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT
// RUN: %safecxx -std=c++20 -S -emit-llvm -DVALID -o - %s | FileCheck %s --check-prefix=CODEGEN

#feature on safety

struct Point {
  int x;
  int y;
  constexpr int sum() const safe { return x + y; }
  constexpr void bump() safe { x = x + 1; }
};

// PRINT: int read(const int ^b) safe {
// PRINT:   return *b;
int read(const int^ b) safe { return *b; }

// PRINT: void write(int ^b) safe {
void write(int^ b) safe { *b = 5; }

// CODEGEN-LABEL: define {{.*}}@_Z5takesU6borrow5Point(ptr
int takes(Point^ p) safe {
  p->bump();
  return p->x + p->sum();
}

int use() safe {
  int x = 1;
  // PRINT: int ^m = ^x;
  int^ m = ^x;
  *m = 2;
  write(m);
  // A mutable borrow converts to a shared borrow.
  const int^ s2 = m;
  int r = read(s2);
  write(^x);
  // PRINT: const int ^s = ^const x;
  const int^ s = ^const x;
  Point pt{1, 2};
  return r + read(s) + read(^x) + takes(^pt);
}

// CODEGEN-LABEL: define {{.*}}@_Z3usev()
// CODEGEN: call {{.*}}@_Z5writeU6borrowi(ptr

template <typename T> T get(const T^ b) safe { return *b; }
static_assert(sizeof(int^) == sizeof(int*));

constexpr int borrow_in_constexpr() {
  int v = 3;
  int^ b = ^v;
  *b = *b + 1;
  return v;
}
static_assert(borrow_in_constexpr() == 4);

constexpr int member_in_constexpr() {
  Point pt{3, 4};
  Point^ b = ^pt;
  b->bump();
  return b->x + b->sum();
}
static_assert(member_in_constexpr() == 12);

int deduce() safe {
  int v = 7;
  return get(^v) + get(^const v);
}

#ifndef VALID
struct Bits { int f : 3; };

void invalid() safe {
  int x = 1;
  const int^ s = ^const x;
  int^ m = s; // expected-error {{cannot initialize a variable of type 'int ^' with an lvalue of type 'const int ^'}}
  *s = 2;     // expected-error {{read-only variable is not assignable}}
  int^ n = nullptr; // expected-error {{cannot initialize a variable of type 'int ^' with an rvalue of type 'std::nullptr_t'}}
  Bits bits{};
  (void)^bits.f; // expected-error {{cannot borrow a bit-field of type 'int'}}
}

void bad_types(int& r) {
  int x = 1;
  int* p = ^x;   // expected-error {{cannot initialize a variable of type 'int *' with an rvalue of type 'int ^'}}
  int&^ a = ^r;  // expected-error {{'a' declared as a borrow of reference type 'int &'}}
  void^ v;       // expected-error {{'v' declared as a borrow of void type 'void'}}
  int b = 0;
  int^ c = ^b;
  (void)(c + 1); // expected-error {{invalid operands to binary expression ('int ^' and 'int')}}
}
#endif
