// Use of an uninitialized variable: only half of a local array of class
// objects is initialized, through a pointer to it, before every element is
// read.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE457_Use_of_Uninitialized_Variable/s01/CWE457_Use_of_Uninitialized_Variable__twointsclass_array_declare_partial_init_01.cpp
// (see third_party/corpus/README.md). The local array becomes
// [TwoIntsClass; 10] and the pointer to it a mutable slice borrow; the
// initialization analysis rejects borrowing the uninitialized array.
// TwoIntsClass is redefined as in std_testcase.h. The Juliet bad() must be
// rejected; goodG2B() and goodB2G() must compile, but they are rejected
// too (see the notes above them).
//
// REQUIRES: safecxx-borrowck, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

class TwoIntsClass {
public:
  int intOne;
  int intTwo;
};

void bad() safe {
  [TwoIntsClass; 10] dataUninitArray; // expected-note {{'dataUninitArray' declared here}}
  [TwoIntsClass; dyn]^ data = ^dataUninitArray; // expected-error {{cannot use uninitialized object 'dataUninitArray' of type '[TwoIntsClass; 10]'}}
  for (int i = 0; i < (10 / 2); i++) {
    data[i].intOne = i;
    data[i].intTwo = i;
  }
  for (int i = 0; i < 10; i++) {
    std2::println(data[i].intOne);
    std2::println(data[i].intTwo);
  }
}

// FALSE POSITIVE: every element is written through the borrow before any is
// read, but the dialect rejects borrowing an uninitialized array, even to
// initialize it (it tracks an array's initialization as a whole, as Rust
// does).
// Good source, bad sink: the source initializes every element.
void goodG2B() safe {
  [TwoIntsClass; 10] dataUninitArray; // expected-note {{'dataUninitArray' declared here}}
  [TwoIntsClass; dyn]^ data = ^dataUninitArray; // expected-error {{cannot use uninitialized object 'dataUninitArray' of type '[TwoIntsClass; 10]'}}
  for (int i = 0; i < 10; i++) {
    data[i].intOne = i;
    data[i].intTwo = i;
  }
  for (int i = 0; i < 10; i++) {
    std2::println(data[i].intOne);
    std2::println(data[i].intTwo);
  }
}

// FALSE POSITIVE: as in goodG2B().
// Bad source, good sink: the sink initializes every element before reading.
void goodB2G() safe {
  [TwoIntsClass; 10] dataUninitArray; // expected-note {{'dataUninitArray' declared here}}
  [TwoIntsClass; dyn]^ data = ^dataUninitArray; // expected-error {{cannot use uninitialized object 'dataUninitArray' of type '[TwoIntsClass; 10]'}}
  for (int i = 0; i < (10 / 2); i++) {
    data[i].intOne = i;
    data[i].intTwo = i;
  }
  for (int i = 0; i < 10; i++) {
    data[i].intOne = i;
    data[i].intTwo = i;
  }
  for (int i = 0; i < 10; i++) {
    std2::println(data[i].intOne);
    std2::println(data[i].intTwo);
  }
}
