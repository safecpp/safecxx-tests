// Use after free: a heap array of structs is destroyed and then read.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE416_Use_After_Free/CWE416_Use_After_Free__new_delete_array_struct_01.cpp
// (see third_party/corpus/README.md). new[]/delete[] becomes a std2::box of
// an array ([twoIntsStruct; 100]) and drp; the uninitialized new[] becomes
// box::make_default(), and printStructLine becomes a formatted println.
// twoIntsStruct is redefined as in std_testcase.h. The Juliet bad() must be
// rejected; goodG2B() and goodB2G() must compile.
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
  std2::box<[twoIntsStruct; 100]> data =
    std2::box<[twoIntsStruct; 100]>::make_default();
  for (size_t i = 0; i < 100; i++) {
    (*mut data)[i].intOne = 1;
    (*mut data)[i].intTwo = 2;
  }
  drp data; // expected-note {{'data' dropped here}}
  std2::println("{} -- {}", (*data)[0].intOne, (*data)[0].intTwo); // expected-error {{cannot use 'data' of type 'std2::box<[twoIntsStruct; 100]>' after it was dropped}}
}

// Good source, bad sink: the array is not destroyed before use.
void goodG2B() safe {
  std2::box<[twoIntsStruct; 100]> data =
    std2::box<[twoIntsStruct; 100]>::make_default();
  for (size_t i = 0; i < 100; i++) {
    (*mut data)[i].intOne = 1;
    (*mut data)[i].intTwo = 2;
  }
  std2::println("{} -- {}", (*data)[0].intOne, (*data)[0].intTwo);
}

// Bad source, good sink: the array is destroyed and not used afterwards.
void goodB2G() safe {
  std2::box<[twoIntsStruct; 100]> data =
    std2::box<[twoIntsStruct; 100]>::make_default();
  for (size_t i = 0; i < 100; i++) {
    (*mut data)[i].intOne = 1;
    (*mut data)[i].intTwo = 2;
  }
  drp data;
}
