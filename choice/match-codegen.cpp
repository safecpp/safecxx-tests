// Code generation for match: the operand's address is kept in a temporary;
// each arm's test branches to the arm or to the next arm's test; a guard
// that fails goes to the next arm too; the arms join at match.end with a
// phi of their values; the path where nothing matches is unreachable. A
// throw arm contributes no value. An lvalue match is a phi of addresses.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -O0 -o - %s | FileCheck %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -O2 -g -o /dev/null %s

#feature on safety

choice C {
  default a,
  b(int),
};

// CHECK-LABEL: define {{.*}} @_Z5guard1C(
// CHECK:         %match.operand = alloca ptr
// CHECK:         store ptr %c, ptr %match.operand
// CHECK-NEXT:    br label %match.arms
// CHECK:       match.arms:
// CHECK:         icmp eq i32 %{{.*}}, 1
// CHECK-NEXT:    br i1 %{{.*}}, label %match.arm, label %match.next
// CHECK:       match.arm:
// CHECK:         icmp sgt i32 %{{.*}}, 0
// CHECK-NEXT:    br i1 %{{.*}}, label %match.body, label %match.next
// CHECK:       match.body:
// CHECK:         br label %match.end
// CHECK:       match.next:
// CHECK:         br label %match.end
// CHECK:       match.end:
// CHECK-NEXT:    %match = phi i32 [ %{{.*}}, %match.body ], [ 0, %match.next ]
int guard(C c) {
  return match(c) {
    .b(x) if x > 0 => x;
    _ => 0;
  };
}

// CHECK-LABEL: define {{.*}} @_Z9must_be_b1C(
// CHECK:       match.next:
// CHECK:         call void @__cxa_throw(
// CHECK-NEXT:    unreachable
// CHECK:       match.end:
// CHECK-NEXT:    %match = phi i32 [ %{{.*}}, %match.arm ]
int must_be_b(C c) {
  return match(c) {
    .b(x) => x;
    .a => throw 1;
  };
}

// CHECK-LABEL: define {{.*}} @_Z8is_small1C(
// CHECK:       match.next{{.*}}:
// CHECK-NEXT:    br label %match.end
// CHECK:       match.end:
// CHECK-NEXT:    %match = phi i1 [ true, %match.body ], [ false, %match.next{{[0-9]*}} ]
bool is_small(C c) { return match(c; .b(x) if x < 10); }

// CHECK-LABEL: define {{.*}} @_Z4cplx1CCdS0_(
// CHECK:       match.end:
// CHECK-NEXT:    %match.r = phi double [ %{{.*}}, %match.arm ], [ %{{.*}}, %match.next ]
// CHECK-NEXT:    %match.i = phi double [ %{{.*}}, %match.arm ], [ %{{.*}}, %match.next ]
_Complex double cplx(C c, _Complex double p, _Complex double q) {
  return match(c) { .b(x) => p; _ => q; };
}

// CHECK-LABEL: define {{.*}} ptr @_Z3refR1CRi(
// CHECK:       match.end:
// CHECK-NEXT:    %match.lvalue = phi ptr [ %{{.*}}, %match.arm ], [ %{{.*}}, %match.next ]
// CHECK-NEXT:    ret ptr %match.lvalue
int &ref(C &c, int &other) {
  return match(mut c) -> int & {
    .b(x) => mut x;
    _ => other;
  };
}
