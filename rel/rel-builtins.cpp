// __rel_read(p) relocates the object p points to into a prvalue, leaving
// the storage uninitialized; __rel_write(p, v) relocates v into the
// uninitialized storage p points to. Both work through raw pointers, so
// they are unsafe operations in a safe context. As in Circle, __rel_read
// accepts a pointer to const; __rel_write needs a mutable pointer.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - -DCODEGEN %s | FileCheck %s

#feature on safety

struct Big {
  int a[8];
  ~Big();
};

#ifdef CODEGEN

// CHECK-LABEL: define {{.*}}@_Z8read_intPi(
// CHECK: [[P:%.*]] = load ptr, ptr %p.addr
// CHECK: load i32, ptr [[P]]
int read_int(int* p) {
  return __rel_read(p);
}

// The object is copied bitwise into the result; no constructor runs.
// CHECK-LABEL: define {{.*}}@_Z8read_bigP3Big(
// CHECK: call void @llvm.memcpy.p0.p0.i64(ptr {{.*}}%agg.result, ptr {{.*}}, i64 32, i1 false)
// CHECK-NOT: call
// CHECK: ret void
Big read_big(Big* p) {
  return __rel_read(p);
}

// CHECK-LABEL: define {{.*}}@_Z9write_intPii(
// CHECK: [[V:%.*]] = load i32, ptr %v.addr
// CHECK: store i32 [[V]], ptr
void write_int(int* p, int v) {
  __rel_write(p, rel v);
}

#else

void sema(int* p, const int* cp, int (*ap)[2], void* vp, Big* bp, Big b) {
  int i = __rel_read(p);
  Big b2 = __rel_read(bp);
  __rel_write(p, 1);
  __rel_write(bp, rel b);
  static_assert(__is_same(decltype(__rel_read(p)), int));
  static_assert(__is_same(decltype(__rel_write(p, 1)), void));

  int c = __rel_read(cp); // Reading through a pointer to const is allowed.
  __rel_read(ap); // expected-error {{first argument to '__rel_read' must be a pointer to an object type that is not an array (have 'int (*)[2]')}}
  __rel_read(vp); // expected-error {{first argument to '__rel_read' must be a pointer to an object type that is not an array (have 'void *')}}
  __rel_read(i);  // expected-error {{first argument to '__rel_read' must be a pointer to an object type that is not an array (have 'int')}}
  __rel_write(cp, 1); // expected-error {{first argument to '__rel_write' must be a pointer to a non-const object type that is not an array (have 'const int *')}}
  __rel_read(); // expected-error {{too few arguments to function call, expected 1, have 0}}
  __rel_write(p); // expected-error {{too few arguments to function call, expected 2, have 1}}
  __rel_write(bp, b2); // expected-error {{implicit copy from an lvalue of type 'Big' is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
}

void safe_context(int* p) safe {
  int i = __rel_read(p); // expected-error {{unsafe}} expected-note {{wrap the statement in an 'unsafe' block}}
  __rel_write(p, 1);     // expected-error {{unsafe}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { int j = __rel_read(p); __rel_write(p, rel j); }
}

#endif
