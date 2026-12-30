// Code generation for choice construction: the alternative's index is stored
// in the tag and the payload is initialized in its member of the storage
// union; a reference payload stores the address. The default constructor
// stores the 'default' alternative's index.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -O0 -o - %s | FileCheck %s

#feature on safety

choice C { a, b(int), c(double) };

// CHECK: %choice.C = type { i8, %"union.C::choice.union" }
// CHECK: %"union.C::choice.union" = type { double }

// CHECK-LABEL: define {{.*}} @_Z6make_bv(
// CHECK: %retval = alloca %choice.C
// CHECK-NEXT: %choice.tag = getelementptr inbounds nuw i8, ptr %retval, i64 0
// CHECK-NEXT: store i8 1, ptr %choice.tag
// CHECK-NEXT: %choice.storage = getelementptr inbounds nuw i8, ptr %retval, i64 8
// CHECK-NEXT: store i32 7, ptr %choice.storage
C make_b() { return C::b(7); }

// CHECK-LABEL: define {{.*}} @_Z6make_cd(
// CHECK: store i8 2, ptr %choice.tag
// CHECK: %[[D:.*]] = load double, ptr %d.addr
// CHECK-NEXT: store double %[[D]], ptr %choice.storage
C make_c(double d) { return .c(d); }

// An alternative without a payload stores only the tag.
// CHECK-LABEL: define {{.*}} @_Z6make_av(
// CHECK: store i8 0, ptr %choice.tag
// CHECK-NEXT: %0 = load
// CHECK-NEXT: ret {
C make_a() { return .a; }

choice Ref { none, r(int &) };
// CHECK-LABEL: define {{.*}} @_Z8make_refRi(
// CHECK: store i8 1, ptr %choice.tag
// CHECK: %[[P:.*]] = load ptr, ptr %i.addr
// CHECK-NEXT: store ptr %[[P]], ptr %choice.storage
Ref make_ref(int &i) { return Ref::r(mut i); }

choice D { x(int), default none };
// CHECK-LABEL: define {{.*}} @_Z9default_dv(
// CHECK: call void @_ZN1DC2Ev(ptr
// CHECK-LABEL: define linkonce_odr {{.*}} @_ZN1DC2Ev(
// CHECK: store i8 1, ptr %choice.tag
D default_d() { D d; return d; }
