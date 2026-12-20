// Use of an uninitialized variable: only half of a new array of structs is
// initialized before every element is read.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE457_Use_of_Uninitialized_Variable/s01/CWE457_Use_of_Uninitialized_Variable__new_struct_array_partial_init_01.cpp
// (see third_party/corpus/README.md). The dialect cannot express an
// allocated but uninitialized array: std2::box and std2::vector hold only
// initialized values. new twoIntsStruct[10] therefore becomes the closest
// equivalent, an uninitialized local array [twoIntsStruct; 10], and
// delete[] goes with it. twoIntsStruct is redefined as in std_testcase.h.
// The Juliet bad() must be rejected; goodG2B() and goodB2G() must compile,
// but the initialization analysis tracks an array as a whole and rejects
// them too (see the notes above them).
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct twoIntsStruct {
  int intOne;
  int intTwo;
};

void bad() safe {
  [twoIntsStruct; 10] data; // expected-note {{'data' declared here}}
  {
    int i;
    for (i = 0; i < (10 / 2); i++) {
      data[i].intOne = i;
      data[i].intTwo = i;
    }
  }
  {
    int i;
    for (i = 0; i < 10; i++) {
      std2::println(data[i].intOne); // expected-error {{cannot use uninitialized object 'data.__elems' of type 'twoIntsStruct[10]'}}
      std2::println(data[i].intTwo);
    }
  }
}

// FALSE POSITIVE: every element is written before any is read, but the
// dialect rejects writing an element of an uninitialized array (it tracks
// an array's initialization as a whole, as Rust does).
// Good source, bad sink: the source initializes every element.
void goodG2B() safe {
  [twoIntsStruct; 10] data; // expected-note {{'data' declared here}}
  {
    int i;
    for (i = 0; i < 10; i++) {
      data[i].intOne = i;
      data[i].intTwo = i;
    }
  }
  {
    int i;
    for (i = 0; i < 10; i++) {
      std2::println(data[i].intOne); // expected-error {{cannot use uninitialized object 'data.__elems' of type 'twoIntsStruct[10]'}}
      std2::println(data[i].intTwo);
    }
  }
}

// FALSE POSITIVE: as in goodG2B().
// Bad source, good sink: the sink initializes every element before reading.
void goodB2G() safe {
  [twoIntsStruct; 10] data; // expected-note {{'data' declared here}}
  {
    int i;
    for (i = 0; i < (10 / 2); i++) {
      data[i].intOne = i;
      data[i].intTwo = i;
    }
  }
  {
    int i;
    for (i = 0; i < 10; i++) {
      data[i].intOne = i;
      data[i].intTwo = i;
    }
  }
  {
    int i;
    for (i = 0; i < 10; i++) {
      std2::println(data[i].intOne); // expected-error {{cannot use uninitialized object 'data.__elems' of type 'twoIntsStruct[10]'}}
      std2::println(data[i].intTwo);
    }
  }
}
