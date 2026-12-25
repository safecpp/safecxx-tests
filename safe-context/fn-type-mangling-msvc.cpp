// The Microsoft mangling of function types has the safe-specifier and the
// lifetime parameters, so functions that differ only in them have different
// names. A
// function's own name is unaffected by either. fn-type-mangling.cpp has the
// Itanium form.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 --target=x86_64-windows-msvc -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

void take(void (*)() safe) {}
void take(void (*)()) {}

void plain() safe {}

template <typename F> void tmpl() {}
template void tmpl<void() safe>();
template void tmpl<void()>();

struct S {};
void member(int (S::*)(int) const safe) {}
void member(int (S::*)(int) const) {}

void lifetimes(const int^ (*)(const int^, const int^/static) safe) {}
void lifetimes(auto (*)/(a, b)(const int^/a, const int^/b) safe -> const int^/a) {}
void lifetimes(auto (*)/(a, b)(const int^/a, const int^/b) safe -> const int^/b) {}
void lifetimes(auto (*)/(a, b)(const int^/a, const int^/b) -> const int^/b) {}

// CHECK-DAG: define {{.*}}@"?take@@YAXP6AU?$__safecxx_fn@XUsafe@@@__clang@@XZ@Z"(
// CHECK-DAG: define {{.*}}@"?take@@YAXP6AXXZ@Z"(
// CHECK-DAG: define {{.*}}@"?plain@@YAXXZ"(
// CHECK-DAG: define {{.*}}@"??$tmpl@$$A6AU?$__safecxx_fn@XUsafe@@@__clang@@XZ@@YAXXZ"(
// CHECK-DAG: define {{.*}}@"??$tmpl@$$A6AXXZ@@YAXXZ"(
// CHECK-DAG: define {{.*}}@"?member@@YAXP8S@@EBAU?$__safecxx_fn@HUsafe@@@__clang@@H@Z@Z"(
// CHECK-DAG: define {{.*}}@"?member@@YAXP8S@@EBAHH@Z@Z"(
// CHECK-DAG: define {{.*}}@"?lifetimes@@YAXP6AU?$__safecxx_fn@U?$__borrow@$$CBH@__clang@@Usafe@@Ult1_f0x0sf0x0@@@__clang@@U?$__borrow@$$CBH@2@0@Z@Z"(
// CHECK-DAG: define {{.*}}@"?lifetimes@@YAXP6AU?$__safecxx_fn@U?$__borrow@$$CBH@__clang@@Usafe@@Ult2_f0x0f0x1f0x0@@@__clang@@U?$__borrow@$$CBH@2@0@Z@Z"(
// CHECK-DAG: define {{.*}}@"?lifetimes@@YAXP6AU?$__safecxx_fn@U?$__borrow@$$CBH@__clang@@Usafe@@Ult2_f0x0f0x1f0x1@@@__clang@@U?$__borrow@$$CBH@2@0@Z@Z"(
// CHECK-DAG: define {{.*}}@"?lifetimes@@YAXP6AU?$__safecxx_fn@U?$__borrow@$$CBH@__clang@@Ult2_f0x0f0x1f0x1@@@__clang@@U?$__borrow@$$CBH@2@0@Z@Z"(
