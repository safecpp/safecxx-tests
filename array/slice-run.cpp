// Runs slice operations: array-to-slice conversions, '~length' and
// '~as_pointer', bounds-checked subscripts, '__slice_pointer', and slice
// pointers and borrows as values (null, copy, comparison, conversion to bool,
// passing and returning).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -g %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s

#feature on safety

using size_t = decltype(sizeof 0);
extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

// A slice borrow is passed as its pointer and its length.
// CHECK-LABEL: define {{.*}} i32 @_Z3sumU6borrowKu15__safecxx_sliceIiE(ptr noundef %s.coerce0, i64 noundef %s.coerce1)
// CHECK: %slice.inbounds = icmp ult i64 %{{.*}}, %slice.len
// CHECK: br i1 %slice.inbounds, label %safecxx.cont, label %safecxx.panic
// CHECK: safecxx.panic:
// CHECK-NEXT: call void @__safecxx_panic(
// CHECK-NEXT: unreachable
// CHECK: safecxx.cont:
// CHECK-NEXT: %slice.elem = getelementptr inbounds
int sum(const [int; dyn]^ s) {
  int total = 0;
  for (size_t i = 0; i < (*s)~length; ++i)
    total += s[i];
  return total;
}

void fill([int; dyn]^ s, int v) {
  for (size_t i = 0; i < (*s)~length; ++i)
    mut (*s)[i] = v + (int)i;
}

// CHECK-LABEL: define {{.*}} { ptr, i64 } @_Z4tailU6borrowu15__safecxx_sliceIiE(
[int; dyn]^ tail([int; dyn]^ s) {
  unsafe { return ^*__slice_pointer((*s)~as_pointer + 1, (*s)~length - 1); }
}

// A legacy reference to a slice is a {pointer, length} pair too, and takes
// no pointer attributes.
// CHECK-LABEL: define {{.*}} i64 @_Z10ref_lengthRKu15__safecxx_sliceIiE(ptr noundef %r.coerce0, i64 noundef %r.coerce1)
size_t ref_length(const [int; dyn]& r) { return r~length; }

struct Holder {
  [int; dyn]* p;
};

// CHECK-LABEL: define {{.*}} i32 @main()
// CHECK: %[[F0:.*]] = insertvalue { ptr, i64 } poison, ptr %carr, 0
// CHECK: insertvalue { ptr, i64 } %[[F0]], i64 4, 1
int main() {
  int carr[4] {1, 2, 3, 4};
  [int; 3] sarr {10, 20, 30};
  check(sum(^carr) == 10);
  check(sum(^sarr) == 60);

  const [char; dyn]^ lit = "abcd";
  check((*lit)~length == 5);
  check((*lit)[4] == 0);

  fill(^carr, 7);
  check(carr[0] == 7 && carr[3] == 10);

  int* second = &sarr[1];
  [int; dyn]^ t = tail(^sarr);
  check((*t)~length == 2 && (*t)[0] == 20 && (*t)[1] == 30);
  check((*t)~as_pointer == second);

  check(ref_length(*t) == 2);

  // CHECK: %slice.ptr.eq = icmp eq ptr
  // CHECK: %slice.len.eq = icmp eq i64
  // CHECK: %slice.eq = and i1 %slice.ptr.eq, %slice.len.eq
  [int; dyn]* p = &carr;
  [int; dyn]* q = nullptr;
  check(p != q && !q && p);
  q = p;
  check(p == q);
  [int; dyn]* shorter = __slice_pointer(carr~as_pointer, 2);
  check(p != shorter);
  check(carr~length == 4 && sarr~length == 3);

  Holder h {&carr};
  check((*h.p)~length == 4);
  h.p = shorter;
  check((*h.p)~length == 2);
  return 0;
}
