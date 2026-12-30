// Code generation for the special members of a choice with a non-trivial
// payload. Each switches on the tag: the copy constructor copies the tag and
// then constructs only the active payload, and the destructor destroys only
// the active payload. Assignment destroys the target and constructs the
// source in its place, unless both are the same object.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -O0 -o - %s | FileCheck %s

#feature on safety

struct S {
  S(int);
  S(const S&);
  S(S&&);
  ~S();
  int x;
};

choice C { a, b(S), c(int) };

template<class T>
choice Opt { default none, some(T) };

C copy(const C& c) { return cpy c; }
// Assigning a prvalue relocates it: the target is destroyed and the new
// value copied in bitwise; operator= is not called.
void assign(C^ dst, const C& src) { *dst = cpy src; }
void assign_op(C^ dst, const C& src) { (*dst).operator=(cpy src); }
Opt<S> copy_opt(const Opt<S>& o) { return cpy o; }

// CHECK-LABEL: define {{.*}} @_Z4copyRK1C(
// CHECK: call void @_ZN1CC{{[12]}}ERKS_(

// CHECK-LABEL: define linkonce_odr {{.*}} @_ZN1CC2ERKS_(
// The tag is copied, then read back to select the payload.
// CHECK: %[[SRCTAG:.*]] = load i8, ptr %choice.tag2
// CHECK-NEXT: store i8 %[[SRCTAG]], ptr %choice.tag
// CHECK: %[[TAG:.*]] = load i8, ptr %choice.tag3
// CHECK-NEXT: switch i8 %[[TAG]], label %choice.cont [
// CHECK-NEXT: i8 1, label %[[B:.*]]
// CHECK-NEXT: i8 2, label %[[C:.*]]
// CHECK-NEXT: ]
// CHECK: [[B]]:
// CHECK: call void @_ZN1SC1ERKS_(
// CHECK: br label %choice.cont
// CHECK: [[C]]:
// CHECK: %[[I:.*]] = load i32, ptr
// CHECK-NEXT: store i32 %[[I]], ptr
// CHECK: br label %choice.cont

// CHECK-LABEL: define {{.*}} @_Z6assignU6borrow1CRKS_(
// CHECK: call void @_ZN1CC{{[12]}}ERKS_(ptr {{.*}}%assign.tmp
// CHECK: call void @_ZN1CD{{[12]}}Ev(
// CHECK-NEXT: call void @llvm.memcpy{{.*}}%assign.tmp
// CHECK-NOT: @_ZN1CaSEOS_
// CHECK: ret void

// CHECK-LABEL: define linkonce_odr {{.*}} @_ZN1CD2Ev(
// CHECK: %[[DTAG:.*]] = load i8, ptr %choice.tag
// CHECK-NEXT: switch i8 %[[DTAG]], label %choice.cont [
// CHECK-NEXT: i8 1, label %choice.alt
// CHECK-NEXT: ]
// CHECK: choice.alt:
// CHECK-NEXT: %choice.storage = getelementptr inbounds nuw i8, ptr %{{.*}}, i64 4
// CHECK-NEXT: call void @_ZN1SD1Ev(ptr {{.*}}%choice.storage)

// CHECK-LABEL: define {{.*}} @_Z9assign_opU6borrow1CRKS_(
// CHECK: call {{.*}} @_ZN1CaSEOS_(

// CHECK-LABEL: define linkonce_odr {{.*}} @_ZN1CaSEOS_(
// CHECK: %[[SAME:.*]] = icmp eq ptr %[[THIS:.*]], %[[SRC:.*]]
// CHECK-NEXT: br i1 %[[SAME]], label %choice.assign.done, label %choice.assign
// CHECK: choice.assign:
// CHECK-NEXT: call void @_ZN1CD{{[12]}}Ev(ptr {{.*}}%[[THIS]])
// CHECK-NEXT: call void @_ZN1CC{{[12]}}EOS_(ptr {{.*}}%[[THIS]], ptr {{.*}}%[[SRC]])
// CHECK: choice.assign.done:
// CHECK-NEXT: ret ptr %[[THIS]]

// An instantiated choice gets the same members.
// CHECK-LABEL: define linkonce_odr {{.*}} @_ZN3OptI1SEC2ERKS1_(
// CHECK: switch i8 %{{.*}}, label %choice.cont [
// CHECK-NEXT: i8 1, label %choice.alt
// CHECK-NEXT: ]
// CHECK: call void @_ZN1SC1ERKS_(

// CHECK-LABEL: define linkonce_odr {{.*}} @_ZN1CC2EOS_(
// CHECK: switch i8
// CHECK: call void @_ZN1SC1EOS_(
