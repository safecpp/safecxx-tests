// The 'unsafe' qualifier has no DWARF representation: debug info describes
// an unsafe-qualified type as the type without it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -S -emit-llvm -g -o - %s | FileCheck %s

#feature on safety

template<class T>
struct Holder {
  unsafe T t;
  const unsafe T c;
};

Holder<int> h { 1, 2 };
int* unsafe p = nullptr;

// CHECK-DAG: !DIGlobalVariable(name: "p", {{.*}}type: [[PTR:![0-9]+]]
// CHECK-DAG: [[PTR]] = !DIDerivedType(tag: DW_TAG_pointer_type, baseType: [[INT:![0-9]+]]
// CHECK-DAG: [[INT]] = !DIBasicType(name: "int"
// CHECK-DAG: !DIDerivedType(tag: DW_TAG_member, name: "t", {{.*}}baseType: [[INT]]
// CHECK-DAG: !DIDerivedType(tag: DW_TAG_member, name: "c", {{.*}}baseType: [[CONST:![0-9]+]]
// CHECK-DAG: [[CONST]] = !DIDerivedType(tag: DW_TAG_const_type, baseType: [[INT]])
