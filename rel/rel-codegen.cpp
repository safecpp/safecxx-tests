// Code generation of `rel` and `drp`. Relocating copies the object's bytes
// and dropping a trivially destructible object does nothing. A variable or
// parameter with a destructor has a drop flag (`<name>.owned`): `rel` and
// `drp` clear it, and its destructor at the end of the scope runs only while
// it is set. Parameters of a class defined with safety on are destroyed by
// the callee. A member subobject named through '.' has a drop flag of its
// own (`<name>.<member>.owned`), and its variable is then destroyed member by
// member.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s

#feature on safety

struct Pair {
  int x, y;
};

struct Noisy {
  int v;
  ~Noisy();
};

struct Holder {
  Noisy n;
  int k;
};

// CHECK-LABEL: define {{.*}}@_Z8relocatei(
// CHECK: [[V:%.*]] = load i32, ptr %i.addr
// CHECK: store i32 [[V]], ptr %j
int relocate(int i) {
  int j = rel i;
  return j;
}

// CHECK-LABEL: define {{.*}}@_Z13relocate_pair4Pair(
// CHECK: call void @llvm.memcpy
Pair relocate_pair(Pair p) {
  Pair q = rel p;
  return q;
}

// CHECK-LABEL: define {{.*}}@_Z4drop4Pair(
// CHECK-NEXT: entry:
// CHECK-NEXT: %p = alloca
// CHECK-NEXT: store i64
// CHECK-NEXT: ret void
void drop(Pair p) {
  drp p;
}

// The callee destroys the parameter, unless it was relocated.
// CHECK-LABEL: define {{.*}}@_Z14relocate_noisy5Noisy(
// CHECK: store i1 true, ptr %n.owned
// CHECK: call void @llvm.memcpy
// CHECK: store i1 false, ptr %n.owned
// CHECK: load i1, ptr %n.owned
// CHECK: call void @_ZN5NoisyD1Ev(
Noisy relocate_noisy(Noisy n) {
  return rel n;
}

// CHECK-LABEL: define {{.*}}@_Z10drop_noisy5Noisy(
// CHECK: store i1 true, ptr %n.owned
// CHECK: store i1 false, ptr %n.owned
// CHECK-NEXT: call void @_ZN5NoisyD1Ev(
// CHECK: load i1, ptr %n.owned
// CHECK: call void @_ZN5NoisyD1Ev(
void drop_noisy(Noisy n) {
  drp n;
}

// A local without rel or drp has no flag.
// CHECK-LABEL: define {{.*}}@_Z5plainv(
// CHECK-NOT: .owned
// CHECK: call void @_ZN5NoisyD1Ev(
// CHECK: ret void
void plain() {
  Noisy n{1};
}

// The caller doesn't destroy the argument.
// CHECK-LABEL: define {{.*}}@_Z4callv(
// CHECK: call void @_Z10drop_noisy5Noisy(
// CHECK-NOT: call void @_ZN5NoisyD1Ev(
// CHECK: ret void
void call() {
  drop_noisy(Noisy{2});
}

// A member has its own flag; the parameter is destroyed member by member.
// CHECK-LABEL: define {{.*}}@_Z14relocate_field6Holder(
// CHECK: store i1 true, ptr %h.n.owned
// CHECK: call void @llvm.memcpy
// CHECK: store i1 false, ptr %h.n.owned
// CHECK: load i1, ptr %h.n.owned
// CHECK: call void @_ZN5NoisyD1Ev(
// CHECK-NOT: call void @_ZN6HolderD1Ev(
// CHECK: ret void
Noisy relocate_field(Holder h) {
  return rel h.n;
}

// CHECK-LABEL: define {{.*}}@_Z10drop_field6Holder(
// CHECK: store i1 true, ptr %h.n.owned
// CHECK: store i1 false, ptr %h.n.owned
// CHECK-NEXT: call void @_ZN5NoisyD1Ev(
// CHECK: load i1, ptr %h.n.owned
// CHECK: call void @_ZN5NoisyD1Ev(
void drop_field(Holder h) {
  drp h.n;
}
