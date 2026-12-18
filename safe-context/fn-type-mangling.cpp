// A safe function type is a distinct type: overloads on pointers to safe and
// unsafe functions coexist, and the safe one mangles with the vendor
// qualifier U4safe. A function's own name is unaffected by its safe-specifier.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

void take(void (*)() safe) {}
void take(void (*)()) {}

void plain() safe {}

template <typename F> void tmpl() {}
template void tmpl<void() safe>();
template void tmpl<void()>();

// A dependent safe(B) in a template signature mangles as the vendor qualifier
// with its condition as a template argument.
template <bool B> void dep(void (*)() safe(B)) {}
template void dep<true>(void (*)() safe);

// A safe-operator in a template signature mangles as a vendor expression.
template <typename F> auto query(F f) -> decltype(f(), safe(f())) {
  return safe(f());
}
bool use_query() { return query(&plain); }

// CHECK-DAG: define {{.*}}@_Z4takePU4safeFvvE(
// CHECK-DAG: define {{.*}}@_Z4takePFvvE(
// CHECK-DAG: define {{.*}}@_Z5plainv(
// CHECK-DAG: define {{.*}}@_Z4tmplIU4safeFvvEEvv(
// CHECK-DAG: define {{.*}}@_Z4tmplIFvvEEvv(
// CHECK-DAG: define {{.*}}@_Z3depILb1EEvPU4safeIXT_EEFvvE(
// CHECK-DAG: define {{.*}}@_Z5queryIPU4safeFvvEEDTcmclfp_Eu4safeXclfp_EEEET_(
