// The Microsoft mangling has the 'unsafe' qualifier too, so a template of
// 'unsafe T' and one of 'T' have different names. As a top-level parameter
// qualifier it is dropped. unsafe-mangling.cpp has the Itanium form.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 --target=x86_64-windows-msvc -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

void m1(unsafe int*) {}
void m1(int*) {}
void m2(int* unsafe) {}
void m3(const unsafe int*) {}
void m4(int* unsafe&) {}

template<class T> void tm() {}
template void tm<unsafe int>();
template void tm<int>();
template void tm<int* unsafe>();

struct S {};
template<class T> struct Box {};
void sub(Box<unsafe S>, S, unsafe S*) {}
unsafe S result() { return S(); }
template<class T> T value() { return T(); }
template unsafe int value<unsafe int>();

// CHECK-DAG: define {{.*}}@"?m1@@YAXPEAU?$__unsafe@H@__clang@@@Z"(
// CHECK-DAG: define {{.*}}@"?m1@@YAXPEAH@Z"(
// CHECK-DAG: define {{.*}}@"?m2@@YAXPEAH@Z"(
// CHECK-DAG: define {{.*}}@"?m3@@YAXPEAU?$__unsafe@$$CBH@__clang@@@Z"(
// CHECK-DAG: define {{.*}}@"?m4@@YAXAEAU?$__unsafe@PEAH@__clang@@@Z"(
// CHECK-DAG: define {{.*}}@"??$tm@U?$__unsafe@H@__clang@@@@YAXXZ"(
// CHECK-DAG: define {{.*}}@"??$tm@H@@YAXXZ"(
// CHECK-DAG: define {{.*}}@"??$tm@U?$__unsafe@PEAH@__clang@@@@YAXXZ"(
// CHECK-DAG: define {{.*}}@"?sub@@YAXU?$Box@U?$__unsafe@US@@@__clang@@@@US@@PEAU?$__unsafe@US@@@__clang@@@Z"(
// CHECK-DAG: define {{.*}}@"?result@@YA?AU?$__unsafe@US@@@__clang@@XZ"(
// CHECK-DAG: define {{.*}}@"??$value@U?$__unsafe@H@__clang@@@@YA?AU?$__unsafe@H@__clang@@XZ"(
