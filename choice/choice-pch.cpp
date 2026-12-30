// Choice declarations survive a precompiled header: the alternatives, their
// payloads, the 'default' alternative and the storage layout are read back.
// Code generation accepts choice-typed objects and pointers, and the copy
// constructor of a choice with a non-trivial payload.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/choice.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -include-pch -Xclang %t/choice.pch %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t/choice.pch \
// RUN:   -Xclang -ast-dump-all %s | FileCheck %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - -Xclang -include-pch -Xclang %t/choice.pch %s \
// RUN:   | FileCheck %s --check-prefix=IR

#ifndef HEADER
#define HEADER
#feature on safety

choice Shape {
  default none,
  circle(double),
  rect(int[2]),
};

template<class T>
choice Opt {
  default none,
  some(T),
};

inline Shape make_circle(double d) { return .circle(d); }
inline Shape make_rect() { return Shape::rect(1, 2); }
template<class T> Opt<T> wrap(T t) { return .some(t); }

// A payload with non-trivial special members; the copy constructor's
// per-payload initializers are read back.
struct Name {
  Name(int);
  Name(const Name&);
  ~Name();
};
choice Tagged { anon, named(Name) };
inline Tagged copy_tagged(const Tagged& t) { return cpy t; }

#else

// CHECK: CXXRecordDecl {{.*}} imported {{.*}}choice Shape definition
// CHECK: ChoiceAlternativeDecl {{.*}} none index 0 default
// CHECK-NEXT: ChoiceAlternativeDecl {{.*}} circle index 1 'double'
// CHECK-NEXT: ChoiceAlternativeDecl {{.*}} rect index 2 'int[2]'

static_assert(sizeof(Shape) == 16);
static_assert(sizeof(Opt<short>) == 4);
static_assert(!__is_aggregate(Shape));

// IR: %choice.Shape = type { i8, %"union.Shape::choice.union" }
// IR: %"union.Shape::choice.union" = type { double }
// The default constructor selects 'none', alternative 0.
// IR: @global_shape = {{.*}}global %choice.Shape { i8 0, %"union.Shape::choice.union" undef }, align 8
// IR: define {{.*}} @_Z10take_shapeP5Shape(
Shape global_shape;
void take_shape(Shape *p) { }

// Construction expressions read back from the PCH, and a template from it
// instantiated here.
// IR-LABEL: define {{.*}} @_Z10use_headerv(
// IR: call {{.*}} @_Z11make_circled(double noundef 1.5
// IR: call {{.*}} @_Z9make_rectv(
// IR: call {{.*}} @_Z4wrapIiE3OptIT_ES1_(i32 noundef 3)
// IR-LABEL: define linkonce_odr {{.*}} @_Z11make_circled(
// IR: store i8 1, ptr %choice.tag
// IR-LABEL: define linkonce_odr {{.*}} @_Z9make_rectv(
// IR: store i8 2, ptr %choice.tag
// IR-LABEL: define linkonce_odr {{.*}} @_Z4wrapIiE3OptIT_ES1_(
// IR: store i8 1, ptr %choice.tag
void use_header() {
  Shape a = make_circle(1.5);
  Shape b = make_rect();
  Opt<int> c = wrap(3);
}

// IR-LABEL: define {{.*}} @_Z8use_copyRK6Tagged(
// IR: call {{.*}} @_Z11copy_taggedRK6Tagged(
// IR: call void @_ZN6TaggedD{{[12]}}Ev(
// IR-LABEL: define linkonce_odr {{.*}} @_Z11copy_taggedRK6Tagged(
// IR: call void @_ZN6TaggedC{{[12]}}ERKS_(
// IR-LABEL: define linkonce_odr {{.*}} @_ZN6TaggedC2ERKS_(
// IR: switch i8 %{{.*}}, label %choice.cont [
// IR-NEXT: i8 1, label %choice.alt
// IR: call void @_ZN4NameC1ERKS_(
void use_copy(const Tagged& t) { Tagged u = copy_tagged(t); }

// expected-no-diagnostics
#endif
