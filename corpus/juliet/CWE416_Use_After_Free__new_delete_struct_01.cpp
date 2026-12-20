// Use after free: a heap struct is destroyed and then read.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE416_Use_After_Free/CWE416_Use_After_Free__new_delete_struct_01.cpp
// (see third_party/corpus/README.md). new/delete becomes std2::box and drp;
// the uninitialized new becomes box::make_default(), whose fields are then
// assigned as in the source, and printStructLine becomes a formatted
// println. twoIntsStruct is redefined as in std_testcase.h. The Juliet bad()
// must be rejected; goodG2B() and goodB2G() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct twoIntsStruct {
  int intOne;
  int intTwo;
};

void bad() safe {
  std2::box<twoIntsStruct> data = std2::box<twoIntsStruct>::make_default();
  mut data->intOne = 1;
  mut data->intTwo = 2;
  drp data; // expected-note {{'data' dropped here}}
  std2::println("{} -- {}", data->intOne, data->intTwo); // expected-error {{cannot use 'data' of type 'std2::box<twoIntsStruct>' after it was dropped}}
}

// Good source, bad sink: the object is not destroyed before use.
void goodG2B() safe {
  std2::box<twoIntsStruct> data = std2::box<twoIntsStruct>::make_default();
  mut data->intOne = 1;
  mut data->intTwo = 2;
  std2::println("{} -- {}", data->intOne, data->intTwo);
}

// Bad source, good sink: the object is destroyed and not used afterwards.
void goodB2G() safe {
  std2::box<twoIntsStruct> data = std2::box<twoIntsStruct>::make_default();
  mut data->intOne = 1;
  mut data->intTwo = 2;
  drp data;
}
