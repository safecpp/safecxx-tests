// Calling a null function pointer, a null pointer to a member function or a weak
// function that nothing defines panics in a safe function.
//
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t
// RUN: %t 0 | FileCheck %s
// RUN: not --crash %t 1 2>&1 | FileCheck %s --check-prefix=POINTER
// RUN: not --crash %t 2 2>&1 | FileCheck %s --check-prefix=MEMBER
// RUN: not --crash %t 3 2>&1 | FileCheck %s --check-prefix=WEAK

#feature on safety

extern "C" int printf(const char*, ...);
extern "C" int atoi(const char*);

int one() safe { return 1; }
int nothing() safe __attribute__((weak));
struct S { int m() safe { return 2; } };

int call(int (*f)() safe) safe { return f(); }
int call_member(int (S::*f)() safe) safe { S s; return (s.*f)(); }
int call_weak() safe { return nothing(); }

int main(int argc, char** argv) {
  switch (atoi(argv[1])) {
  // CHECK: 3
  case 0: printf("%d\n", call(&one) + call_member(&S::m)); break;
  // POINTER: called a null function pointer
  case 1: return call(nullptr);
  // MEMBER: called a null pointer to a member function
  case 2: return call_member(nullptr);
  // WEAK: called a null function pointer
  case 3: return call_weak();
  }
}
