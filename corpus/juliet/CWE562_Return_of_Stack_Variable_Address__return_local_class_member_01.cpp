// Return of a stack address: a function returns a pointer into a member of
// a local object, which is destroyed when the function returns.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE562_Return_of_Stack_Variable_Address/CWE562_Return_of_Stack_Variable_Address__return_local_class_member_01.cpp
// (see third_party/corpus/README.md). The returned const int* becomes a
// shared slice borrow of the member array; the helpers take no borrow
// parameters, so their result is a /static borrow, as Rust would need. The
// source's function-local static HelperClass is never modified, so it
// becomes a static const object, which safe code may name (a mutable static
// needs an unsafe block). The source's constructor assigns the member
// array's elements one by one; an element can be written only into an
// array that is initialized as a whole, so the array is initialized in the
// member initializer list instead. The
// Juliet bad() must be rejected; good1() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

class HelperClass {
  [int; 2] intArray;

public:
  HelperClass() safe : intArray{0x41, 0x42} {}

  const [int; dyn]^ getIntArray(const self^) safe {
    return ^const self->intArray;
  }
};

const [int; dyn]^/static helperBad() safe {
  HelperClass HelperClass;
  return HelperClass.getIntArray(); // expected-error {{'HelperClass' goes out of scope while it is still borrowed}} expected-note {{shared borrow of 'HelperClass' created here}}
}

void bad() safe {
  std2::println((*helperBad())[0]);
}

// The object is static, so the borrow of its member outlives the call.
const [int; dyn]^/static helperGood1() safe {
  static const HelperClass HelperClass;
  return HelperClass.getIntArray();
}

void good1() safe {
  std2::println((*helperGood1())[0]);
}
