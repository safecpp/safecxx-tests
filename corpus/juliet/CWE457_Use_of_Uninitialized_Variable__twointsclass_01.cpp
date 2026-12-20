// Use of an uninitialized variable: the fields of a local class object are
// read before they are assigned.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE457_Use_of_Uninitialized_Variable/s01/CWE457_Use_of_Uninitialized_Variable__twointsclass_01.cpp
// (see third_party/corpus/README.md). The local stays a default-initialized
// local, and the initialization analysis tracks each field. TwoIntsClass is
// redefined as in std_testcase.h. The Juliet bad() must be rejected;
// goodG2B() and goodB2G() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

class TwoIntsClass {
public:
  int intOne;
  int intTwo;
};

void bad() safe {
  TwoIntsClass data; // expected-note 2 {{'data' declared here}}
  std2::println(data.intOne); // expected-error {{cannot use uninitialized object 'data.intOne' of type 'int'}}
  std2::println(data.intTwo); // expected-error {{cannot use uninitialized object 'data.intTwo' of type 'int'}}
}

// Good source, bad sink: the fields are assigned before they are read.
void goodG2B() safe {
  TwoIntsClass data;
  data.intOne = 1;
  data.intTwo = 2;
  std2::println(data.intOne);
  std2::println(data.intTwo);
}

// Bad source, good sink: the sink assigns the fields before reading them.
void goodB2G() safe {
  TwoIntsClass data;
  data.intOne = 1;
  data.intTwo = 2;
  std2::println(data.intOne);
  std2::println(data.intTwo);
}
