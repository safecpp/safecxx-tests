// What an attribute promises of a safe function isn't checked, so the code
// generated doesn't rely on it. That of any other function is relied on.
//
// RUN: %safecxx -std=c++20 -O1 -Xclang -disable-llvm-passes -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

// CHECK: define dso_local noundef ptr @{{.*}}keeps_null{{.*}}(ptr noundef %
__attribute__((returns_nonnull, nonnull)) int* keeps_null(int* p) safe { return nullptr; }
// CHECK: define dso_local noundef nonnull ptr @{{.*}}trusted{{.*}}(ptr noundef nonnull %
__attribute__((returns_nonnull, nonnull)) int* trusted(int* p) { return p; }
// CHECK: define dso_local noundef i32 @{{.*}}changes{{.*}} [[A:#[0-9]+]] {
__attribute__((const)) int changes(int^ p) safe { *p = 1; return 0; }
// A naked function without assembly is an ordinary one.
// CHECK-LABEL: define dso_local void @{{.*}}empty
// CHECK: ret void
__attribute__((naked)) void empty() safe { }
// CHECK: attributes [[A]] = {
// CHECK-NOT: memory(none)
