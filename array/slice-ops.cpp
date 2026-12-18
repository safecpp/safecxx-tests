// Semantic checks for slice operations: conversions from arrays to slice
// pointers and borrows, '~length' and '~as_pointer', subscripts on slices,
// '__slice_pointer', and the conversions and casts that slice pointers
// reject.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print -DVALID_ONLY %s | FileCheck %s

#feature on safety

using size_t = decltype(sizeof 0);
template<class A, class B> constexpr bool same = false;
template<class A> constexpr bool same<A, A> = true;

int carr[4];
[int; 4] sarr;
const int ccarr[2] = {1, 2};

// CHECK-LABEL: void conversions(
void conversions() {
  [int; dyn]^ s1 = ^carr;
  [int; dyn]^ s2 = ^sarr;
  const [int; dyn]^ s3 = s1;
  const [int; dyn]^ s4 = ^const carr;
  const [int; dyn]^ s5 = ^ccarr;
  const [char; dyn]^ lit = "abc";
  [int; dyn]* p1 = &carr;
  const [int; dyn]* p2 = &ccarr;
  [int; dyn]* p3 = nullptr;
  [int; dyn]* p4 = __slice_pointer(carr + 1, 2);
  static_assert(same<decltype((*s1)~length), size_t>);
  static_assert(same<decltype((*s1)~as_pointer), int*>);
  static_assert(same<decltype((*s4)~as_pointer), const int*>);
  static_assert(same<decltype(sarr~length), size_t>);
  static_assert(same<decltype(carr~as_pointer), int*>);
  static_assert(same<decltype((*s1)[0]), int&>);
  static_assert(same<decltype(s1[0]), int&>);
  static_assert(same<decltype((*s4)[0]), const int&>);
  static_assert(same<decltype(*s1), [int; dyn]&>);
  static_assert(same<decltype(__slice_pointer(ccarr, 1)), const [int; dyn]*>);
  static_assert(same<decltype(&*s1), [int; dyn]*>);
  bool b1 = p1 == p3;
  bool b2 = p1 != nullptr;
  bool b3 = !p3;
  if (p1) {}
  p3 = p1;
  auto r5 = ([int; dyn]*)&carr;
}

// CHECK-LABEL: size_t properties(
// CHECK: return (*s)~length + carr~length;
size_t properties(const [int; dyn]^ s) {
  return (*s)~length + carr~length;
}

// Slice subscripts are bounds-checked, so they are allowed in a safe context.
int safe_subscript(const [int; dyn]^ s, size_t i) safe {
  return s[i] + (*s)[i] + (int)(*s)~length;
}

#ifndef VALID_ONLY
void errors(void *vp, [int; dyn]^ s1, [int; dyn]* p1) {
  (void)s1~length; // expected-error {{'~length' must be applied to an array or slice, not '[int; dyn] ^'}}
  (void)p1~as_pointer; // expected-error {{'~as_pointer' must be applied to an array or slice, not '[int; dyn] *'}}
  int x = 0;
  (void)x~length; // expected-error {{'~length' must be applied to an array or slice, not 'int'}}
  int* ip = p1; // expected-error {{cannot initialize a variable of type 'int *' with an lvalue of type '[int; dyn] *'}}
  void* vp2 = p1; // expected-error {{cannot initialize a variable of type 'void *' with an lvalue of type '[int; dyn] *'}}
  [int; dyn]* bad = carr; // expected-error {{cannot initialize a variable of type '[int; dyn] *' with an lvalue of type 'int[4]'}}
  [long; dyn]* wrong = &carr; // expected-error {{cannot initialize a variable of type '[long; dyn] *' with an rvalue of type 'int (*)[4]'}}
  [int; dyn]* fromconst = &ccarr; // expected-error {{cannot initialize a variable of type '[int; dyn] *' with an rvalue of type 'const int (*)[2]'}}
  auto r1 = reinterpret_cast<int*>(p1); // expected-error {{cannot convert between slice pointer type '[int; dyn] *' and 'int *'}}
  auto r2 = reinterpret_cast<[int; dyn]*>(&carr); // expected-error {{cannot convert between slice pointer type '[int; dyn] *' and 'int (*)[4]'}}
  auto r3 = static_cast<[int; dyn]*>(vp); // expected-error {{cannot convert between slice pointer type '[int; dyn] *' and 'void *'}}
  auto r4 = (unsigned long)p1; // expected-error {{cast from pointer to smaller type 'unsigned long' loses information}}
  (void)__slice_pointer(&carr, 1); // expected-error {{first argument to '__slice_pointer' must be a pointer to an object type that is not an array or slice (have 'int (*)[4]')}}
  (void)__slice_pointer(5, 1); // expected-error {{first argument to '__slice_pointer' must be a pointer to an object type that is not an array or slice (have 'int')}}
  (void)__slice_pointer(p1, 1); // expected-error {{first argument to '__slice_pointer' must be a pointer to an object type that is not an array or slice (have '[int; dyn] *')}}
  (void)(*s1)[1.5]; // expected-error {{array subscript is not an integer}}
  (void)p1[0]; // expected-error {{subscript of pointer to incomplete type '[int; dyn]'}}
  (void)[int; 3]{1, 2, 3}~as_pointer; // expected-error {{cannot take the address of an rvalue of type '[int; 3]'}}
}
#endif
