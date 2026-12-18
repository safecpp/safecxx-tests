// A slice of an incomplete element type compiles where only its length and
// data pointer are used, as in a recursive type whose own definition holds
// a vector of itself (Rust's `enum Json { Array(Vec<Json>) }`). Element
// access needs the complete type (see slice-types.cpp).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -o - %s | FileCheck %s
// RUN: %safecxx -std=c++20 -fno-exceptions -g -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

struct Incomplete;

// CHECK-LABEL: define {{.*}}i64 @_Z3len
// CHECK: ret i64
unsigned long len(const [Incomplete; dyn]^ s) safe { return (*s)~length; }

// CHECK-LABEL: define {{.*}}ptr @_Z4data
// CHECK: ret ptr
const Incomplete* data(const [Incomplete; dyn]^ s) safe {
  return (*s)~as_pointer;
}

// CHECK-LABEL: define {{.*}}i64 @_Z4pass
// CHECK: call {{.*}}i64 @_Z3len
unsigned long pass(const [Incomplete; dyn]^ s) safe { return len(s); }

// A class may name slices of itself before it is complete.
struct Node {
  int value;
  unsigned long count(const [Node; dyn]^ children) const safe {
    return (*children)~length;
  }
  int first(const [Node; dyn]^ children) const safe {
    return (*children)[0].value;
  }
};

// CHECK-LABEL: define {{.*}}i32 @_Z5firstv
int first() safe {
  Node nodes[2] { { 1 }, { 2 } };
  Node n { 0 };
  return n.first(^nodes) + static_cast<int>(n.count(^nodes));
}
