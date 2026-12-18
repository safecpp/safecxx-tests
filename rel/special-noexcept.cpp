// Relocation constructors are always noexcept ("an uncaught exception ...
// will panic and terminate"); a written potentially-throwing exception
// specification is an error. This is stricter than the draft, which doesn't
// say such a specification is ill-formed, and than Circle 226, which accepts
// it. A '= trivial' destructor or relocation
// constructor does nothing, so it is also 'safe noexcept'. '= trivial'
// belongs on the declaration in the class: triviality is settled when the
// class is completed.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s 2>/dev/null \
// RUN:   | FileCheck %s

#feature on safety

struct Noisy {
  int* p;
  ~Noisy();
};

// CHECK-LABEL: CXXRecordDecl {{.*}} struct UserRel definition
// CHECK: CXXMethodDecl {{.*}} operator rel 'void (UserRel) noexcept'
struct UserRel {
  int* p;
  operator rel(UserRel);
};

// CHECK-LABEL: CXXRecordDecl {{.*}} struct TrivialRel definition
// CHECK: CXXMethodDecl {{.*}} operator rel 'void (TrivialRel) noexcept safe'
struct TrivialRel {
  int* p;
  ~TrivialRel();
  operator rel(TrivialRel) = trivial;
};

// The template pattern is left alone; its instantiations are adjusted.
// CHECK-LABEL: CXXRecordDecl {{.*}} struct ManuallyDrop definition
// CHECK: CXXDestructorDecl {{.*}} ~ManuallyDrop<T> 'void ()' trivial
// CHECK-LABEL: ClassTemplateSpecializationDecl {{.*}} struct ManuallyDrop definition
// CHECK: CXXDestructorDecl {{.*}} ~ManuallyDrop 'void () noexcept safe'
template <typename T>
struct ManuallyDrop {
  T t;
  ~ManuallyDrop() = trivial;
};

// A safe destructor means the class is relocated trivially.
void relocate(ManuallyDrop<Noisy> m) safe {
  ManuallyDrop<Noisy> m2 = rel m;
}

struct ThrowingRel {
  int* p;
  operator rel(ThrowingRel) noexcept(false); // expected-error {{a relocation constructor cannot be potentially throwing}}
};

struct ThrowingTrivial {
  int* p;
  ~ThrowingTrivial() noexcept(false) = trivial; // expected-error {{a trivial destructor cannot be potentially throwing}}
};

template <bool B>
struct MaybeThrowing {
  int* p;
  operator rel(MaybeThrowing) noexcept(B); // expected-error {{a relocation constructor cannot be potentially throwing}}
};
MaybeThrowing<true> ok_instance;
MaybeThrowing<false> bad_instance; // expected-note {{in instantiation of template class 'MaybeThrowing<false>' requested here}}

// A definition outside the class may leave out the implied noexcept.
// CHECK-LABEL: CXXRecordDecl {{.*}} struct OutOfClassBody definition
// CHECK: CXXMethodDecl {{.*}} operator rel 'void (OutOfClassBody) noexcept'
// CHECK: CXXMethodDecl {{.*}} parent {{.*}} operator rel 'void (OutOfClassBody) noexcept'
struct OutOfClassBody {
  int v;
  operator rel(OutOfClassBody u);
};
OutOfClassBody::operator rel(OutOfClassBody u) { v = u.v; }

struct OutOfClass {
  int* p;
  ~OutOfClass();
  operator rel(OutOfClass);
};
OutOfClass::~OutOfClass() = trivial; // expected-error {{'= trivial' must be on the declaration in the class, not on a later definition}}
OutOfClass::operator rel(OutOfClass) = trivial; // expected-error {{'= trivial' must be on the declaration in the class, not on a later definition}}

template <typename T>
struct OutOfClassTemplate {
  T t;
  ~OutOfClassTemplate();
};
template <typename T>
OutOfClassTemplate<T>::~OutOfClassTemplate() = trivial; // expected-error {{'= trivial' must be on the declaration in the class, not on a later definition}}
