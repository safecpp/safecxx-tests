// Implicit shared borrows of lvalues, derived-to-base conversion of borrows,
// lifetime extension of borrowed temporaries, and Microsoft mangling of
// borrow types.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -DVALID -o - %s | FileCheck %s --check-prefix=CODEGEN
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -DVALID --target=x86_64-windows-msvc -o - %s | FileCheck %s --check-prefix=MSVC

#feature on safety

struct Base { int b; };
struct Other { int o; };
struct Derived : Other, Base { int d; };

// MSVC-DAG: define {{.*}}@"?read@@YAHU?$__borrow@$$CBH@__clang@@@Z"
int read(const int^ p) safe { return *p; } // #read
int readBase(const Base^ p) safe { return p->b; }
// MSVC-DAG: define {{.*}}@"?writeBase@@YAHU?$__borrow@UBase@@@__clang@@@Z"
int writeBase(Base^ p) safe { p->b = 1; return p->b; }

#ifdef VALID

// An lvalue binds to a shared borrow parameter as if by '^const'.
// CODEGEN-LABEL: define {{.*}}@_Z11shared_bindv(
// CODEGEN: call {{.*}}@_Z4readU6borrowKi(ptr {{.*}}%x)
// CODEGEN: call {{.*}}@_Z4readU6borrowKi(ptr {{.*}}%y)
int shared_bind() safe {
  int x = 3;
  const int y = 4;
  return read(x) + read(y);
}

// A prvalue binds to a shared borrow through a temporary, as in Circle.
// CODEGEN-LABEL: define {{.*}}@_Z9temp_bindv(
// CODEGEN: call {{.*}}@_Z4readU6borrowKi(ptr
// CODEGEN: call {{.*}}@_Z8readBaseU6borrowK4Base(ptr
int temp_bind() safe {
  const int^ c = 5;
  return read(7) + readBase(Base{2}) + *c;
}

// Base is at offset 4 in Derived, after Other.
// CODEGEN-LABEL: define {{.*}}@_Z7upcastsv(
// CODEGEN: getelementptr inbounds i8, ptr %{{.*}}, i64 4
int upcasts() safe {
  Derived d{};
  Derived^ pd = ^d;
  Base^ pb = pd;
  int r = writeBase(pb);
  const Base^ cb = ^const d;
  return r + readBase(cb) + readBase(d);
}

// A temporary borrowed in a variable's initializer lives as long as the
// variable.
struct Noisy { int v; ~Noisy(); };
int use(const Noisy^ n) safe;

// CODEGEN-LABEL: define {{.*}}@_Z8extendedv(
// CODEGEN-NOT: call void @_ZN5NoisyD1Ev
// CODEGEN: call {{.*}}@_Z3useU6borrowK5Noisy(
// CODEGEN: call void @_ZN5NoisyD1Ev
int extended() {
  const Noisy^ n = ^const Noisy{5};
  int r = use(n);
  return r;
}

#else

void errors() {
  int x = 1;
  Base b{};
  Derived d{};
  struct Bits { int f : 3; } bits{};
  Derived^ down = ^b;  // expected-error {{cannot initialize a variable of type 'Derived ^' with an rvalue of type 'Base ^'}}
  Base^ drops = ^const d; // expected-error {{cannot initialize a variable of type 'Base ^' with an rvalue of type 'const Derived ^'}}
  int^ m = x;          // expected-error {{cannot initialize a variable of type 'int ^' with an lvalue of type 'int'}}
  int^ t = 5;          // expected-error {{cannot initialize a variable of type 'int ^' with an rvalue of type 'int'}}
  read(bits.f);        // expected-error {{no matching function for call to 'read'}}
                       // expected-note@#read {{candidate function not viable}}
}

#endif
