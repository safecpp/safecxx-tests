// The 'unsafe' qualifier mangles as the vendor qualifier U6unsafe, ahead of
// the cv-qualifiers. As a top-level parameter qualifier it is dropped from
// the function type, like const.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

void m1(unsafe int*) {}
void m1(int*) {}
void m2(int* unsafe) {}
void m3(const unsafe int*) {}

template<class T> void tm() {}
template void tm<unsafe int>();
template void tm<int>();
template void tm<int* unsafe>();

// The unsafe-qualified class type and the class type are distinct
// substitution candidates.
struct S {};
template<class T> struct Box {};
void sub(Box<unsafe S>, S, unsafe S*) {}

// CHECK-DAG: define {{.*}}@_Z3sub3BoxIU6unsafe1SES0_PS1_(
// CHECK-DAG: define {{.*}}@_Z2m1PU6unsafei(
// CHECK-DAG: define {{.*}}@_Z2m1Pi(
// CHECK-DAG: define {{.*}}@_Z2m2Pi(
// CHECK-DAG: define {{.*}}@_Z2m3PU6unsafeKi(
// CHECK-DAG: define {{.*}}@_Z2tmIU6unsafeiEvv(
// CHECK-DAG: define {{.*}}@_Z2tmIiEvv(
// CHECK-DAG: define {{.*}}@_Z2tmIU6unsafePiEvv(
